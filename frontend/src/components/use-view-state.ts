"use client";

import { useSyncExternalStore } from "react";

export const ALL_VERSIONS = "__all__";

export type RangeId = "30" | "90" | "365" | "all";

export const RANGES: { id: RangeId; label: string; days: number | null }[] = [
  { id: "30", label: "30 days", days: 30 },
  { id: "90", label: "90 days", days: 90 },
  { id: "365", label: "12 months", days: 365 },
  { id: "all", label: "All time", days: null },
];

export const DEFAULT_RANGE: RangeId = "90";

export type ViewState = {
  version: string;
  range: RangeId;
};

// What the reader is looking at lives in the address bar rather than in
// React state, for three reasons: a view of one release over one window
// becomes a link somebody can send, there is only one source of truth
// to get wrong, and reading it on mount with useState+useEffect is
// exactly the pattern react-hooks/set-state-in-effect objects to.
//
// replaceState rather than assigning location.hash: picking a window
// from a dropdown is not a navigation, and Back should leave the page
// rather than walk back through every selection. The cost is that
// replaceState fires no event, so this store notifies its own
// subscribers.

const listeners = new Set<() => void>();

function isRange(value: string): value is RangeId {
  return RANGES.some((range) => range.id === value);
}

function read(): ViewState {
  const params = new URLSearchParams(window.location.hash.replace(/^#/, ""));
  const version = params.get("v");
  const range = params.get("r");
  return {
    version: version ?? ALL_VERSIONS,
    range: range && isRange(range) ? range : DEFAULT_RANGE,
  };
}

// useSyncExternalStore compares snapshots by identity, so this has to
// hand back the SAME object until something actually changes - a fresh
// object every call is an infinite render loop.
let snapshot: ViewState = { version: ALL_VERSIONS, range: DEFAULT_RANGE };

function getSnapshot(): ViewState {
  const next = read();
  if (next.version !== snapshot.version || next.range !== snapshot.range) {
    snapshot = next;
  }
  return snapshot;
}

const serverSnapshot: ViewState = {
  version: ALL_VERSIONS,
  range: DEFAULT_RANGE,
};

function subscribe(onChange: () => void): () => void {
  listeners.add(onChange);
  // Still worth listening for: someone editing the URL by hand, or
  // following a link to the page they are already on.
  window.addEventListener("hashchange", onChange);
  return () => {
    listeners.delete(onChange);
    window.removeEventListener("hashchange", onChange);
  };
}

export function setView(next: Partial<ViewState>): void {
  const current = read();
  const merged = { ...current, ...next };
  const params = new URLSearchParams();
  if (merged.version !== ALL_VERSIONS) params.set("v", merged.version);
  if (merged.range !== DEFAULT_RANGE) params.set("r", merged.range);
  const hash = params.toString();
  window.history.replaceState(
    null,
    "",
    `${window.location.pathname}${hash ? `#${hash}` : ""}`,
  );
  for (const listener of listeners) listener();
}

export function useViewState(): ViewState {
  // The server cannot know the hash - browsers do not send it - so the
  // first render is always the default view, and the real one arrives
  // on hydration.
  return useSyncExternalStore(subscribe, getSnapshot, () => serverSnapshot);
}
