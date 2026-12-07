import { useCallback, useEffect, useRef } from "react";
import { ApiError, api } from "./api";
import type { Alarm, Health, StateSnapshot } from "./types";

export function useSupervisionRefresh(
  token: string | null,
  applyState: (state: StateSnapshot) => void,
  setHealth: (health: Health) => void,
  setAlarms: (alarms: Alarm[]) => void,
  setError: (error: string) => void,
  setWsOnline: (online: boolean) => void,
) {
  const session = useRef<{ refresh: () => Promise<void>; stop: () => void } | null>(null);
  const pending = useRef<Promise<void> | null>(null);
  const refresh = useCallback(async () => session.current?.refresh(), []);
  const stop = useCallback(() => session.current?.stop(), []);

  useEffect(() => {
    if (!token) return;
    const controller = new AbortController();
    const { signal } = controller;
    const active = () => !signal.aborted && api.getToken() === token;
    let socket: WebSocket | null = null;
    let retry = 0;
    const freshnessMs = 1500;
    let openedAt = 0;
    let lastFrameAt = Number.NEGATIVE_INFINITY;
    let lastFrame: string | undefined;
    let lastState: StateSnapshot | undefined;
    let telemetryVersion = 0;
    let connectionVersion = 0;
    let refreshVersion = 0;

    const publish = (next: StateSnapshot) => {
      if (lastState && (next.time_ns < lastState.time_ns ||
        (next.time_ns === lastState.time_ns &&
          next.command_sequence < lastState.command_sequence))) return false;
      lastState = next;
      applyState(next);
      return true;
    };

    const update = async (forceState: boolean) => {
      const version = telemetryVersion;
      const connection = connectionVersion;
      const revision = refreshVersion;
      // Wait for every request to settle, including when one fails early.
      const [state, health, alarms] = await Promise.allSettled([
        forceState || Date.now() - lastFrameAt >= freshnessMs
          ? api.state(signal) : Promise.resolve(undefined),
        api.health(signal), api.alarms(signal),
      ]);
      if (!active() || connection !== connectionVersion || revision !== refreshVersion) return;
      if (state.status === "fulfilled" && state.value && version === telemetryVersion &&
          publish(state.value)) lastFrame = undefined;
      if (health.status === "fulfilled") setHealth(health.value);
      if (alarms.status === "fulfilled") setAlarms(alarms.value);
      const failure = [state, health, alarms].find((result) => result.status === "rejected");
      setError(failure
        ? failure.reason instanceof ApiError ? `${failure.reason.code}: ${failure.reason.message}` : "API no disponible"
        : "");
    };

    let current: Promise<void> | null = null;
    const run = async (forceState = false) => {
      if (current) return current;
      // A replaced session may still be settling its aborted requests.
      if (pending.current) await pending.current;
      if (!active()) return;
      if (current) return current;
      const batch = update(forceState);
      current = batch;
      pending.current = batch;
      try {
        await batch;
      } finally {
        current = null;
        if (pending.current === batch) pending.current = null;
      }
    };

    const connect = () => {
      if (!active()) return;
      const ws = new WebSocket(api.telemetryUrl(), api.telemetryProtocols());
      socket = ws;
      const isCurrent = () => active() && socket === ws;
      ws.onopen = () => {
        if (!isCurrent()) return;
        openedAt = Date.now();
        setWsOnline(true);
      };
      ws.onmessage = (message) => {
        if (!isCurrent()) return;
        try {
          if (message.data !== lastFrame) {
            const next = JSON.parse(message.data) as StateSnapshot;
            if (!Number.isFinite(next.time_ns) || !Number.isFinite(next.command_sequence) ||
                !publish(next)) return;
            lastFrame = message.data;
          }
          lastFrameAt = Date.now();
          telemetryVersion++;
        } catch {
          // Polling remains available if a telemetry frame is malformed.
        }
      };
      ws.onclose = () => {
        if (!isCurrent()) return;
        socket = null;
        // A replacement connection may reach a runtime with a reset clock.
        connectionVersion++;
        lastState = undefined;
        lastFrame = undefined;
        lastFrameAt = Number.NEGATIVE_INFINITY;
        setWsOnline(false);
        retry = window.setTimeout(connect, 2000);
      };
      ws.onerror = () => { if (isCurrent()) ws.close(); };
    };
    connect();
    void run();
    const interval = window.setInterval(() => {
      if (socket?.readyState === WebSocket.OPEN &&
          Date.now() - Math.max(openedAt, lastFrameAt) >= freshnessMs) socket.close();
      void run();
    }, 1000);
    const cleanup = () => {
      controller.abort();
      window.clearInterval(interval);
      window.clearTimeout(retry);
      socket?.close();
      socket = null;
    };
    session.current = {
      refresh: async () => {
        if (current) {
          // A manual refresh after a command needs a fresh batch.
          refreshVersion++;
          await current;
        }
        await run(true);
      },
      stop: cleanup,
    };
    return () => {
      cleanup();
      session.current = null;
    };
  }, [token, applyState, setHealth, setAlarms, setError, setWsOnline]);

  return { refresh, stop };
}
