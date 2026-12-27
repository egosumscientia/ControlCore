import { useCallback, useEffect, useRef, useState } from "react";

export const PANEL_RESIZER_KEY_STEP = 20;

export function clampPanelWidth(
  width: number,
  containerWidth: number,
  options: { min?: number; max?: number; minMain?: number } = {},
) {
  const min = options.min ?? 260;
  const max = options.max ?? 620;
  const minMain = options.minMain ?? 420;
  const availableMax = containerWidth > 0 ? containerWidth - minMain - 24 : max;
  const upper = Math.max(min, Math.min(max, availableMax));
  return Math.min(Math.max(width, min), upper);
}

export function useContainerWidth<T extends HTMLElement = HTMLElement>() {
  const [node, setNode] = useState<T | null>(null);
  const [width, setWidth] = useState(0);
  useEffect(() => {
    if (!node) {
      setWidth(0);
      return;
    }
    const measure = () => setWidth(node.getBoundingClientRect().width);
    measure();
    if (typeof ResizeObserver === "undefined") {
      window.addEventListener("resize", measure);
      return () => window.removeEventListener("resize", measure);
    }
    const observer = new ResizeObserver(measure);
    observer.observe(node);
    return () => observer.disconnect();
  }, [node]);
  return [setNode, width] as const;
}

export function PanelResizer({
  label,
  width,
  containerWidth,
  min = 260,
  max = 620,
  minMain = 420,
  defaultValue,
  onResize,
}: {
  label: string;
  width: number;
  containerWidth: number;
  min?: number;
  max?: number;
  minMain?: number;
  defaultValue?: number;
  onResize: (width: number) => void;
}) {
  const [dragging, setDragging] = useState(false);
  const drag = useRef({ active: false, startX: 0, startWidth: width });
  const bounds = useCallback(
    (value: number) => clampPanelWidth(value, containerWidth, { min, max, minMain }),
    [containerWidth, min, max, minMain],
  );
  const upper = bounds(Number.POSITIVE_INFINITY);
  const lower = Math.min(min, upper);
  const current = Math.min(Math.max(width, lower), upper);
  const boundsRef = useRef(bounds);
  const onResizeRef = useRef(onResize);
  boundsRef.current = bounds;
  onResizeRef.current = onResize;

  useEffect(() => {
    if (!dragging) return;
    const move = (event: PointerEvent) => {
      if (!drag.current.active) return;
      event.preventDefault();
      const next = drag.current.startWidth + (drag.current.startX - event.clientX);
      onResizeRef.current(boundsRef.current(next));
    };
    const stop = () => {
      drag.current.active = false;
      setDragging(false);
    };
    window.addEventListener("pointermove", move, { passive: false });
    window.addEventListener("pointerup", stop);
    window.addEventListener("pointercancel", stop);
    document.body.classList.add("is-resizing-panel");
    return () => {
      window.removeEventListener("pointermove", move);
      window.removeEventListener("pointerup", stop);
      window.removeEventListener("pointercancel", stop);
      document.body.classList.remove("is-resizing-panel");
    };
  }, [dragging]);

  const startDrag = (event: React.PointerEvent<HTMLDivElement>) => {
    if (event.button !== 0) return;
    event.preventDefault();
    drag.current = { active: true, startX: event.clientX, startWidth: current };
    setDragging(true);
  };

  const onKeyDown = (event: React.KeyboardEvent<HTMLDivElement>) => {
    const step = event.shiftKey ? PANEL_RESIZER_KEY_STEP * 3 : PANEL_RESIZER_KEY_STEP;
    let next: number | null = null;
    if (event.key === "ArrowLeft") next = current + step;
    else if (event.key === "ArrowRight") next = current - step;
    else if (event.key === "Home") next = lower;
    else if (event.key === "End") next = upper;
    if (next === null) return;
    event.preventDefault();
    onResize(bounds(next));
  };

  return (
    <div
      className={`panel-resizer${dragging ? " is-dragging" : ""}`}
      role="separator"
      aria-orientation="vertical"
      aria-label={label}
      aria-valuemin={Math.round(lower)}
      aria-valuemax={Math.round(upper)}
      aria-valuenow={Math.round(current)}
      tabIndex={0}
      title={`${label} (arrastre o use ←/→)`}
      onPointerDown={startDrag}
      onKeyDown={onKeyDown}
      onDoubleClick={() => {
        if (defaultValue !== undefined) onResize(bounds(defaultValue));
      }}
    />
  );
}
