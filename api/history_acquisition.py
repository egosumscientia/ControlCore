"""B40.1 decoupled history acquisition.

The sampler only reads the runtime. It never writes control state, commands or
protections. Records enter a bounded queue; if the queue or PostgreSQL is not
available the record is dropped and a gap is recorded. The control loop is
never blocked by persistence.
"""

from __future__ import annotations

import json
import os
import queue
import threading
import time
from contextlib import nullcontext
from pathlib import Path
from typing import Any

from history_contract import MAGNITUDES, HistoryValidationError, decimal_text, new_id, now_iso

MEASUREMENT_MAGNITUDES = {
    "speed": "speed_rpm",
    "current": "current_a",
    "bus_voltage": "bus_voltage_v",
    "motor_temperature": "motor_temperature_c",
    "power_temperature": "power_temperature_c",
    "duty": "duty",
}

FAMILY_MAGNITUDES = {
    "d_current_a": "d_current_a",
    "q_current_a": "q_current_a",
    "field_current_a": "field_current_a",
    "position_rad": "position_rad",
    "torque_reference_nm": "torque_reference_nm",
}

QUALITY_BY_STATUS = {
    "valid": "valida",
    "stale": "parcial",
    "invalid": "no_valida",
    "unknown": "no_calculable",
}


class HistoryAcquisition:
    def __init__(
        self,
        service,
        store,
        *,
        installation_id: str | None = None,
        asset_id: str | None = None,
        axis_id: str | None = None,
        data_mode: str | None = None,
        origin: str | None = None,
        clock_domain: str | None = None,
        sample_interval: float | None = None,
        queue_size: int = 10000,
        batch_size: int = 500,
    ) -> None:
        self.service = service
        self.store = store
        self.installation_id = installation_id or os.environ.get("CONTROLCORE_INSTALLATION_ID", "lab")
        self.asset_id = asset_id or os.environ.get("CONTROLCORE_HISTORY_ASSET_ID", "core-01")
        self.axis_id = axis_id or os.environ.get("CONTROLCORE_HISTORY_AXIS_ID", "axis-1")
        self.data_mode = data_mode or os.environ.get("CONTROLCORE_HISTORY_DATA_MODE", "simulado")
        self.origin = origin or os.environ.get("CONTROLCORE_HISTORY_ORIGIN", "simulado")
        self.clock_domain = clock_domain or os.environ.get("CONTROLCORE_HISTORY_CLOCK_DOMAIN", "real")
        self.sample_interval = float(
            sample_interval
            if sample_interval is not None
            else os.environ.get("CONTROLCORE_HISTORY_INTERVAL", "1.0")
        )
        self.queue: queue.Queue[dict[str, Any]] = queue.Queue(maxsize=max(1, queue_size))
        self.batch_size = max(1, batch_size)
        self.spool_path = Path(os.environ.get(
            "CONTROLCORE_HISTORY_GAP_SPOOL",
            str(self._default_spool_path()),
        ))
        self.spool_max = max(1, int(os.environ.get(
            "CONTROLCORE_HISTORY_GAP_SPOOL_MAX", "10000"
        )))
        self._spool: list[dict[str, Any]] = []
        self.spool_pending = 0
        self.spool_lost = 0
        self.duplicates = 0
        self.rejected = 0
        self.last_error = ""
        self._load_spool()
        self._stop = threading.Event()
        self._sampler: threading.Thread | None = None
        self._writer: threading.Thread | None = None
        self._lock = threading.RLock()
        self.session: dict[str, Any] | None = None
        self.sequence = 0
        self.dropped = 0
        self.written = 0
        self.last_time_ns = 0
        self.last_wall_time = now_iso()
        self.last_event_id = 0
        self._state_name: str | None = None
        self._state_code = 0
        self._state_start_ns = 0
        self._state_start_at = ""
        self._state_interval_id = ""
        self._last_capture_ns = -1
        self.running = False

    @staticmethod
    def _default_spool_path() -> Path:
        state_dir = os.environ.get("CONTROLCORE_STATE_DIR")
        if state_dir:
            return Path(state_dir).expanduser() / "run" / "history-gaps.jsonl"
        return Path(__file__).resolve().parent.parent / ".controlcore" / "run" / "history-gaps.jsonl"

    def _load_spool(self) -> None:
        self.spool_quarantined = 0
        if not self.spool_path.exists() and not self.spool_path.is_symlink():
            return
        try:
            descriptor = os.open(
                self.spool_path,
                os.O_RDONLY | getattr(os, "O_NOFOLLOW", 0),
            )
            with os.fdopen(descriptor, "r", encoding="utf-8") as handle:
                self._spool = [json.loads(line) for line in handle if line.strip()]
            self.spool_pending = len(self._spool)
        except Exception as error:
            self._quarantine_spool(error)

    def _quarantine_spool(self, error: Exception) -> None:
        quarantine = self.spool_path.with_name(
            f"{self.spool_path.name}.corrupt-{int(time.time())}"
        )
        try:
            os.replace(self.spool_path, quarantine)
            self.spool_quarantined = 1
            self.last_error = f"spool corrupt or unsafe; preserved at {quarantine}: {error}"
        except OSError as move_error:
            self.last_error = f"spool unreadable and could not be preserved: {move_error}"
        self._spool = []
        self.spool_pending = 0

    def _write_spool(self) -> None:
        self.spool_path.parent.mkdir(parents=True, exist_ok=True, mode=0o700)
        temporary = self.spool_path.with_name(f"{self.spool_path.name}.tmp")
        descriptor = os.open(
            temporary,
            os.O_WRONLY
            | os.O_CREAT
            | os.O_TRUNC
            | getattr(os, "O_NOFOLLOW", 0),
            0o600,
        )
        with os.fdopen(descriptor, "w", encoding="utf-8") as output:
            for item in self._spool:
                output.write(json.dumps(item, ensure_ascii=False, sort_keys=True) + "\n")
            output.flush()
            os.fsync(output.fileno())
        os.replace(temporary, self.spool_path)
        try:
            os.chmod(self.spool_path, 0o600)
        except OSError:
            pass
        self.spool_pending = len(self._spool)

    def _spool_gap(self, gap: dict[str, Any]) -> bool:
        with self._lock:
            self._spool.append(gap)
            if len(self._spool) > self.spool_max:
                self._spool.pop(0)
                self.spool_lost += 1
            try:
                self._write_spool()
                return True
            except Exception as error:
                self.last_error = str(error)
                return False

    def _flush_spool(self) -> None:
        with self._lock:
            if not self._spool:
                return
            remaining = []
            for index, gap in enumerate(self._spool):
                try:
                    self.store.record_gap(gap)
                    continue
                except Exception as error:
                    self.last_error = str(error)
                    remaining.extend(self._spool[index:])
                    break
            self._spool = remaining
            try:
                self._write_spool()
            except Exception as error:
                self.last_error = str(error)

    # ---- lifecycle -------------------------------------------------------
    def start(self) -> None:
        with self._lock:
            if self.running or self._writer is not None:
                return
            self._ensure_session()
            self._flush_spool()
            self._stop.clear()
            self.running = True
            self._sampler = threading.Thread(target=self._sampler_loop, name="controlcore-history-sampler", daemon=True)
            self._writer = threading.Thread(target=self._writer_loop, name="controlcore-history-writer", daemon=True)
            self._sampler.start()
            self._writer.start()

    def stop(self) -> None:
        with self._lock:
            if not self.running:
                if self._writer is not None:
                    return
                self._finish_session()
                return
            self.running = False
            self._stop.set()
        for thread in (self._sampler, self._writer):
            if thread is not None:
                thread.join()
        with self._lock:
            self._finish_session()
            self._sampler = None
            self._writer = None

    def _finish_session(self) -> None:
        writer = getattr(self.store, "writer", nullcontext)
        with writer():
            self._flush_direct()
            self._close_state_interval(self.last_time_ns, self.last_wall_time)
            self._flush_direct()
        self._end_session()

    def _sampler_loop(self) -> None:
        while not self._stop.is_set():
            try:
                self.capture_once()
            except Exception as error:  # pragma: no cover - defensive
                self.last_error = str(error)
            self._stop.wait(self.sample_interval)

    def _writer_loop(self) -> None:
        writer = getattr(self.store, "writer", nullcontext)
        with writer():
            while not self._stop.is_set():
                batch = self._next_batch(timeout=0.5)
                if batch:
                    self._write_batch(batch)

    def _next_batch(self, timeout: float) -> list[dict[str, Any]]:
        batch: list[dict[str, Any]] = []
        try:
            first = self.queue.get(timeout=timeout)
        except queue.Empty:
            return batch
        batch.append(first)
        while len(batch) < self.batch_size:
            try:
                batch.append(self.queue.get_nowait())
            except queue.Empty:
                break
        return batch

    # ---- capture ---------------------------------------------------------
    def capture_once(self) -> dict[str, Any]:
        """Read the runtime once and enqueue samples/states/events."""
        with self._lock:
            self._ensure_session()
            state = self.service.state()
            self.sequence += 1
            time_ns = int(state.get("time_ns", 0))
            wall_time = now_iso()
            self.last_time_ns = time_ns
            self.last_wall_time = wall_time
            samples = []
            if time_ns != self._last_capture_ns:
                samples = self._samples_from_state(state, time_ns, wall_time)
                self._last_capture_ns = time_ns
            for sample in samples:
                self._enqueue({"kind": "sample", "payload": sample})
            self._track_state(state, time_ns, wall_time)
            self._capture_events(wall_time)
            return {
                "session_id": self.session["session_id"] if self.session else "",
                "samples": len(samples),
                "queued": self.queue.qsize(),
                "dropped": self.dropped,
                "written": self.written,
            }

    def _samples_from_state(self, state: dict[str, Any], time_ns: int, wall_time: str) -> list[dict[str, Any]]:
        samples: list[dict[str, Any]] = []
        measurements = state.get("measurements", {})
        for key, magnitude in MEASUREMENT_MAGNITUDES.items():
            measurement = measurements.get(key)
            if not isinstance(measurement, dict):
                continue
            status = str(measurement.get("status", "unknown"))
            value = measurement.get("value")
            if status not in QUALITY_BY_STATUS:
                status = "unknown"
            sample_status = status if status in ("valid", "stale", "invalid") else "absent"
            if status == "unknown":
                sample_status = "absent" if value is None else "invalid"
            text = None
            if value is not None and sample_status != "absent":
                try:
                    text = decimal_text(value)
                except Exception:
                    sample_status = "invalid"
            if sample_status == "valid" and text is None:
                sample_status = "absent"
            samples.append(
                {
                    "sample_id": new_id("sample"),
                    "session_id": self.session["session_id"],
                    "installation_id": self.installation_id,
                    "asset_id": self.asset_id,
                    "axis_id": self.axis_id,
                    "magnitude": magnitude,
                    "unit": MAGNITUDES[magnitude],
                    "time_ns": int(time_ns),
                    "wall_time": wall_time,
                    "sequence": self.sequence,
                    "value": text,
                    "sample_status": sample_status,
                    "quality": QUALITY_BY_STATUS.get(status, "no_calculable"),
                    "data_mode": self.data_mode,
                    "source_kind": "runtime",
                    "source_ref": f"state.measurements.{key}",
                }
            )
        try:
            family = self.service.family_state()
        except Exception:
            family = {}
        if family and family.get("family"):
            valid = bool(family.get("valid"))
            for key, magnitude in FAMILY_MAGNITUDES.items():
                if key not in family:
                    continue
                value = family.get(key)
                text = None
                if value is not None:
                    try:
                        text = decimal_text(value)
                    except Exception:
                        valid = False
                samples.append(
                    {
                        "sample_id": new_id("sample"),
                        "session_id": self.session["session_id"],
                        "installation_id": self.installation_id,
                        "asset_id": self.asset_id,
                        "axis_id": self.axis_id,
                        "magnitude": magnitude,
                        "unit": MAGNITUDES[magnitude],
                        "time_ns": int(time_ns),
                        "wall_time": wall_time,
                        "sequence": self.sequence,
                        "value": text,
                        "sample_status": "valid" if valid and text is not None else "invalid",
                        "quality": "valida" if valid and text is not None else "no_valida",
                        "data_mode": self.data_mode,
                        "source_kind": "family",
                        "source_ref": f"family.{key}",
                    }
                )
        return samples

    def _track_state(self, state: dict[str, Any], time_ns: int, wall_time: str) -> None:
        name = str(state.get("state", "UNKNOWN"))
        code = int(state.get("state_code", 0))
        if self._state_name is None:
            self._state_name = name
            self._state_code = code
            self._state_start_ns = time_ns
            self._state_start_at = wall_time
            self._state_interval_id = new_id("state")
            self._emit_current_interval(time_ns, wall_time)
            return
        if name != self._state_name:
            self._close_state_interval(time_ns, wall_time)
            self._state_name = name
            self._state_code = code
            self._state_start_ns = time_ns
            self._state_start_at = wall_time
            self._state_interval_id = new_id("state")
        self._emit_current_interval(time_ns, wall_time)

    def _emit_current_interval(self, end_ns: int, end_at: str) -> None:
        if self._state_name is None or self.session is None:
            return
        if int(end_ns) <= int(self._state_start_ns):
            return
        interval = {
            "interval_id": self._state_interval_id,
            "session_id": self.session["session_id"],
            "installation_id": self.installation_id,
            "asset_id": self.asset_id,
            "axis_id": self.axis_id,
            "state": self._state_name,
            "state_code": self._state_code,
            "start_ns": int(self._state_start_ns),
            "end_ns": int(end_ns),
            "start_at": self._state_start_at,
            "end_at": end_at,
            "quality": "valida",
            "data_mode": self.data_mode,
            "source_kind": "runtime",
            "source_ref": "state",
        }
        self._enqueue({"kind": "state", "payload": interval})

    def _close_state_interval(self, end_ns: int, end_at: str) -> None:
        if self._state_name is None or self.session is None:
            return
        if int(end_ns) > int(self._state_start_ns):
            self._emit_current_interval(end_ns, end_at)
        self._state_name = None
        self._state_code = 0
        self._state_interval_id = ""

    def _capture_events(self, wall_time: str) -> None:
        try:
            events = self.service.events(1000)
        except Exception:
            return
        for event in events:
            event_id = int(event.get("id", 0))
            if event_id <= self.last_event_id:
                continue
            self.last_event_id = event_id
            self._enqueue(
                {
                    "kind": "event",
                    "payload": {
                        "source_event_id": str(event_id),
                        "session_id": self.session["session_id"],
                        "installation_id": self.installation_id,
                        "asset_id": self.asset_id,
                        "axis_id": "",
                        "event_type": event.get("type", ""),
                        "severity": event.get("severity", ""),
                        "state": event.get("state", ""),
                        "code": event.get("code", ""),
                        "cause": event.get("cause", ""),
                        "context": event.get("context", ""),
                        "correlation": event.get("correlation", ""),
                        "time_ns": int(event.get("timestamp_ns", 0)),
                        "wall_time": wall_time,
                        "source_kind": "event_log",
                        "source_ref": str(event_id),
                    },
                }
            )

    # ---- queue and persistence ------------------------------------------
    def _enqueue(self, record: dict[str, Any]) -> bool:
        try:
            self.queue.put_nowait(record)
            return True
        except queue.Full:
            self.dropped += 1
            self._record_gap("queue_full", 1)
            return False

    def _record_gap(self, cause: str, dropped: int) -> None:
        if self.session is None:
            return
        start_ns = self.last_time_ns
        end_ns = self.last_time_ns + 1
        gap = {
            "gap_id": new_id("gap"),
            "session_id": self.session["session_id"],
            "installation_id": self.installation_id,
            "asset_id": self.asset_id,
            "start_ns": start_ns,
            "end_ns": end_ns,
            "cause": cause,
            "quality": "no_valida",
            "dropped": dropped,
        }
        try:
            self.store.record_gap(gap)
            self._flush_spool()
            return
        except Exception as error:  # pragma: no cover - environment dependent
            self.last_error = str(error)
        if not self._spool_gap(gap):
            self.spool_lost += dropped

    def _write_batch(self, batch: list[dict[str, Any]]) -> None:
        groups: dict[str, list[dict[str, Any]]] = {"sample": [], "state": [], "event": []}
        for record in batch:
            groups.setdefault(record["kind"], []).append(record["payload"])
        try:
            transaction = getattr(self.store, "write_transaction", nullcontext)
            written = 0
            with transaction():
                if groups["sample"]:
                    inserted = self.store.append_samples(groups["sample"])
                    written += inserted
                    self.duplicates += len(groups["sample"]) - inserted
                if groups["state"]:
                    written += self.store.append_state_intervals(groups["state"])
                if groups["event"]:
                    inserted = self.store.append_events(groups["event"])
                    written += inserted
                    self.duplicates += len(groups["event"]) - inserted
            self.written += written
            self.last_error = ""
            self._flush_spool()
        except HistoryValidationError as error:
            self.last_error = str(error)
            self.rejected += len(batch)
        except Exception as error:  # pragma: no cover - environment dependent
            self.last_error = str(error)
            self.dropped += len(batch)
            self._record_gap("database_unavailable", len(batch))

    def _flush_direct(self) -> None:
        batch = []
        while True:
            try:
                batch.append(self.queue.get_nowait())
            except queue.Empty:
                break
        if batch:
            self._write_batch(batch)

    def flush_once(self) -> int:
        """Synchronously write all queued records; useful for tests and shutdown."""
        self._flush_direct()
        return self.written

    # ---- session ---------------------------------------------------------
    def _ensure_session(self) -> None:
        if self.session is not None:
            return
        state = self.service.state()
        time_ns = int(state.get("time_ns", 0))
        wall_time = now_iso()
        seed = os.environ.get("CONTROLCORE_HISTORY_SEED", "0") if self.clock_domain in ("simulated", "accelerated") else None
        session = {
            "session_id": new_id("ses"),
            "installation_id": self.installation_id,
            "clock_domain": self.clock_domain,
            "time_scale": os.environ.get("CONTROLCORE_HISTORY_TIME_SCALE", "1"),
            "seed": seed,
            "origin": self.origin,
            "family": str(state.get("family", "")),
            "variant": str(state.get("variant", "")),
            "configuration_version": int(state.get("configuration_version", 0)),
            "configuration_hash": str(state.get("configuration_hash", "")),
            "scenario_ref": os.environ.get("CONTROLCORE_HISTORY_SCENARIO", "") or None,
            "started_ns": time_ns,
            "started_at": wall_time,
            "ended_ns": None,
            "ended_at": None,
        }
        self.store.create_session(session)
        self.session = session
        self.last_time_ns = time_ns
        self.last_wall_time = wall_time

    def _end_session(self) -> None:
        if self.session is None or self.session.get("ended_ns") is not None:
            return
        try:
            self.store.update_session(
                self.session["session_id"],
                ended_ns=self.last_time_ns,
                ended_at=now_iso(),
            )
        except Exception as error:  # pragma: no cover - environment dependent
            self.last_error = str(error)
        self.session["ended_ns"] = self.last_time_ns
        self.session["ended_at"] = now_iso()

    # ---- status ----------------------------------------------------------
    def status(self) -> dict[str, Any]:
        return {
            "running": self.running,
            "backend": getattr(self.store, "backend", "unknown"),
            "persistent": bool(getattr(self.store, "persistent", False)),
            "session_id": self.session["session_id"] if self.session else "",
            "installation_id": self.installation_id,
            "asset_id": self.asset_id,
            "axis_id": self.axis_id,
            "data_mode": self.data_mode,
            "clock_domain": self.clock_domain,
            "queued": self.queue.qsize(),
            "dropped": self.dropped,
            "written": self.written,
            "spool_pending": self.spool_pending,
            "spool_lost": self.spool_lost,
            "spool_quarantined": getattr(self, "spool_quarantined", 0),
            "last_error": self.last_error,
            "last_time_ns": self.last_time_ns,
        }
