import "@testing-library/jest-dom/vitest";

class FakeWebSocket {
  onopen: ((event: Event) => void) | null = null;
  onmessage: ((event: MessageEvent) => void) | null = null;
  onclose: ((event: CloseEvent) => void) | null = null;
  onerror: ((event: Event) => void) | null = null;

  constructor(public url: string) {
    window.setTimeout(() => this.onopen?.(new Event("open")), 0);
  }

  close() {
    this.onclose?.(new CloseEvent("close"));
  }
}

Object.defineProperty(globalThis, "WebSocket", {
  value: FakeWebSocket,
  writable: true,
});

