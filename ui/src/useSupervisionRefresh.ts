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
    let lastState: StateSnapshot | undefined;
    let telemetryVersion = 0;
    let connectionVersion = 0;
    let refreshVersion = 0;

    const publish = (next: StateSnapshot) => {
      if (lastState && (next.time_ns < lastState.time_ns ||
        (next.time_ns === lastState.time_ns &&
          next.command_sequence < lastState.command_sequence))) return;
      lastState = next;
      applyState(next);
    };

    const update = async () => {
      const version = telemetryVersion;
      const connection = connectionVersion;
      const revision = refreshVersion;
      // Wait for every request to settle, including when one fails early.
      const [state, health, alarms] = await Promise.allSettled([
        api.state(signal), api.health(signal), api.alarms(signal),
      ]);
      if (!active() || connection !== connectionVersion || revision !== refreshVersion) return;
      if (state.status === "fulfilled" && version === telemetryVersion) publish(state.value);
      if (health.status === "fulfilled") setHealth(health.value);
      if (alarms.status === "fulfilled") setAlarms(alarms.value);
      const failure = [state, health, alarms].find((result) => result.status === "rejected");
      setError(failure
        ? failure.reason instanceof ApiError ? `${failure.reason.code}: ${failure.reason.message}` : "API no disponible"
        : "");
    };

    let current: Promise<void> | null = null;
    const run = async () => {
      if (current) return current;
      // A replaced session may still be settling its aborted requests.
      if (pending.current) await pending.current;
      if (!active()) return;
      if (current) return current;
      const batch = update();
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
      const ws = new WebSocket(api.telemetryUrl());
      socket = ws;
      const isCurrent = () => active() && socket === ws;
      ws.onopen = () => {
        if (!isCurrent()) return;
        setWsOnline(true);
      };
      ws.onmessage = (message) => {
        if (!isCurrent()) return;
        try {
          const next = JSON.parse(message.data) as StateSnapshot;
          telemetryVersion++;
          publish(next);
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
        setWsOnline(false);
        retry = window.setTimeout(connect, 2000);
      };
      ws.onerror = () => { if (isCurrent()) ws.close(); };
    };
    connect();
    void run();
    const interval = window.setInterval(() => void run(), 1000);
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
        await run();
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
