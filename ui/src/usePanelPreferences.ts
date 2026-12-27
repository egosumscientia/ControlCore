import { useCallback, useEffect, useRef, useState } from "react";

export type RightPanelState = "expanded" | "collapsed" | "hidden";

export type PanelPreferences = {
  left: boolean;
  right: RightPanelState;
  rightWidth: number;
};

export const DEFAULT_PANEL_PREFERENCES: PanelPreferences = {
  left: true,
  right: "expanded",
  rightWidth: 320,
};

const STORAGE_PREFIX = "controlcore.panels.v1:";

function sanitize(value: unknown, defaults: PanelPreferences): PanelPreferences {
  if (!value || typeof value !== "object") return defaults;
  const raw = value as Record<string, unknown>;
  const width = Number(raw.rightWidth);
  return {
    left: typeof raw.left === "boolean" ? raw.left : defaults.left,
    right: raw.right === "expanded" || raw.right === "collapsed" || raw.right === "hidden"
      ? raw.right
      : defaults.right,
    rightWidth: Number.isFinite(width) && width > 0 ? width : defaults.rightWidth,
  };
}

export function usePanelPreferences(
  scope: string | undefined,
  defaults: PanelPreferences = DEFAULT_PANEL_PREFERENCES,
) {
  const key = scope ? `${STORAGE_PREFIX}${scope}` : "";
  const read = useCallback((): PanelPreferences => {
    if (!key) return defaults;
    try {
      const stored = window.localStorage.getItem(key);
      return stored ? sanitize(JSON.parse(stored), defaults) : defaults;
    } catch {
      return defaults;
    }
  }, [key, defaults]);
  const [preferences, setPreferencesState] = useState<PanelPreferences>(read);
  const lastKey = useRef(key);
  useEffect(() => {
    if (lastKey.current === key) return;
    lastKey.current = key;
    setPreferencesState(read());
  }, [key, read]);
  const setPreferences = useCallback(
    (next: PanelPreferences | ((current: PanelPreferences) => PanelPreferences)) => {
      setPreferencesState((current) => {
        const value = typeof next === "function" ? next(current) : next;
        if (key) {
          try {
            window.localStorage.setItem(key, JSON.stringify(value));
          } catch {
            // The preference still applies for the active session if storage is unavailable.
          }
        }
        return value;
      });
    },
    [key],
  );
  return [preferences, setPreferences] as const;
}
