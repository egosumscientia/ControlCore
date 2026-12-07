import { act, renderHook } from "@testing-library/react";
import { afterEach, beforeEach, expect, it, vi } from "vitest";
import { api } from "../api";
import type { Health, StateSnapshot } from "../types";
import { useSupervisionRefresh } from "../useSupervisionRefresh";

function deferred<T>() {
  let resolve!: (value: T) => void;
  let reject!: (reason: Error) => void;
  const promise = new Promise<T>((ok, fail) => { resolve = ok; reject = fail; });
  return { promise, resolve, reject };
}

const snapshot = (time_ns: number) => ({ time_ns, command_sequence: 1 } as StateSnapshot);

class Socket {
  static current: Socket;
  static OPEN = 1;
  readyState = 0;
  onmessage?: (event: { data: string }) => void;
  onopen?: () => void;
  onclose?: () => void;
  close = vi.fn(() => { this.readyState = 3; this.onclose?.(); });

  constructor() { Socket.current = this; }

  open() {
    this.readyState = Socket.OPEN;
    this.onopen?.();
  }

  frame(state: StateSnapshot) {
    this.onmessage?.({ data: JSON.stringify(state) });
  }
}

function mount() {
  const state = vi.fn();
  const health = vi.fn();
  const alarms = vi.fn();
  const error = vi.fn();
  const online = vi.fn();
  const hook = renderHook(() => useSupervisionRefresh("session", state, health, alarms, error, online));
  return { ...hook, state, health, alarms, error, online };
}

beforeEach(() => {
  vi.useFakeTimers();
  vi.stubGlobal("WebSocket", Socket);
  api.setToken("session");
  vi.spyOn(api, "alarms").mockResolvedValue([]);
});

afterEach(() => {
  vi.restoreAllMocks();
  vi.useRealTimers();
  vi.unstubAllGlobals();
  api.setToken(null);
});

it("serializes timed refreshes and discards telemetry received out of order", async () => {
  const old = deferred<StateSnapshot>();
  const slowHealth = deferred<Health>();
  const state = vi.spyOn(api, "state").mockReturnValueOnce(old.promise).mockResolvedValue(snapshot(3));
  vi.spyOn(api, "health").mockReturnValueOnce(slowHealth.promise).mockResolvedValue({} as Health);
  const hook = mount();
  act(() => {
    Socket.current.open();
    Socket.current.frame(snapshot(2));
  });
  await act(async () => {
    old.resolve(snapshot(1));
    await vi.advanceTimersByTimeAsync(1000);
  });
  expect(state).toHaveBeenCalledTimes(1);
  await act(async () => { slowHealth.resolve({} as Health); });
  act(() => { Socket.current.frame(snapshot(1)); });
  expect(hook.state.mock.calls).toEqual([[snapshot(2)]]);
  await act(async () => { await vi.advanceTimersByTimeAsync(1000); });
  expect(state).toHaveBeenCalledTimes(2);
  expect(hook.state.mock.calls).toEqual([[snapshot(2)], [snapshot(3)]]);
});

it("queues a fresh manual batch and suppresses the previous response", async () => {
  const old = deferred<StateSnapshot>();
  const state = vi.spyOn(api, "state").mockReturnValueOnce(old.promise).mockResolvedValue(snapshot(2));
  vi.spyOn(api, "health").mockResolvedValue({} as Health);
  const hook = mount();
  const refresh = hook.result.current.refresh();
  expect(state).toHaveBeenCalledTimes(1);
  await act(async () => {
    old.resolve(snapshot(1));
    await refresh;
  });
  expect(state).toHaveBeenCalledTimes(2);
  expect(hook.state.mock.calls).toEqual([[snapshot(2)]]);
});

it.each(["logout", "unmount"])("waits for all requests after failure and invalidates pending work on %s", async (reason) => {
  const slow = deferred<StateSnapshot>();
  const state = vi.spyOn(api, "state").mockReturnValue(slow.promise);
  vi.spyOn(api, "health").mockRejectedValue(new Error("health failed"));
  const hook = mount();
  await act(async () => { await vi.advanceTimersByTimeAsync(2000); });
  expect(state).toHaveBeenCalledTimes(1);
  act(() => {
    if (reason === "logout") hook.result.current.stop();
    else hook.unmount();
  });
  expect(state.mock.calls[0][0]?.aborted).toBe(true);
  expect(Socket.current.close).toHaveBeenCalled();
  await act(async () => {
    Socket.current.frame(snapshot(4));
    slow.resolve(snapshot(3));
    await vi.advanceTimersByTimeAsync(1000);
  });
  expect(state).toHaveBeenCalledTimes(1);
  for (const publish of [hook.state, hook.health, hook.alarms, hook.error, hook.online]) {
    expect(publish).not.toHaveBeenCalled();
  }
});

it("skips fresh state polling, deduplicates frames and recovers a stale socket", async () => {
  const state = vi.spyOn(api, "state").mockResolvedValue(snapshot(5));
  const health = vi.spyOn(api, "health").mockResolvedValue({} as Health);
  const hook = mount();
  await act(async () => {});
  const first = Socket.current;
  act(() => {
    first.open();
    first.frame(snapshot(6));
    first.frame(snapshot(6));
  });
  await act(async () => { await vi.advanceTimersByTimeAsync(1000); });
  expect(state).toHaveBeenCalledTimes(1);
  expect(health).toHaveBeenCalledTimes(2);
  expect(hook.state.mock.calls).toEqual([[snapshot(5)], [snapshot(6)]]);
  await act(async () => { await vi.advanceTimersByTimeAsync(1000); });
  expect(first.close).toHaveBeenCalledTimes(1);
  expect(state).toHaveBeenCalledTimes(2);
  await act(async () => { await vi.advanceTimersByTimeAsync(2000); });
  expect(Socket.current).not.toBe(first);
});
