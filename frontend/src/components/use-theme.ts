"use client";

import { useSyncExternalStore } from "react";

import { type Theme, currentTheme } from "@/components/theme-toggle";

/**
 * The theme the page is actually in.
 *
 * It is NOT React state, and that is the point: the current theme lives
 * in two places React does not own - the data-theme attribute on <html>
 * (stamped by a script before the first paint, and by the toggle) and
 * the operating system's preference. useSyncExternalStore subscribes to
 * both and gives back a value that is always what the CSS is using. The
 * alternative, a useState corrected from a useEffect, renders one frame
 * of the wrong answer and trips react-hooks/set-state-in-effect.
 *
 * Anything drawn with real colour values rather than CSS variables - an
 * SVG chart, in this case - needs this. Everything else should use the
 * tokens and never know which theme it is in.
 */
function subscribe(onChange: () => void): () => void {
  const observer = new MutationObserver(onChange);
  observer.observe(document.documentElement, {
    attributes: true,
    attributeFilter: ["data-theme"],
  });

  const media = window.matchMedia("(prefers-color-scheme: light)");
  media.addEventListener("change", onChange);

  return () => {
    observer.disconnect();
    media.removeEventListener("change", onChange);
  };
}

// The server has no idea which theme this viewer is in. Dark is the
// answer it gives during hydration; the real one arrives in the same
// commit, before anything is painted that depends on it.
const serverSnapshot = (): Theme => "dark";

export function useTheme(): Theme {
  return useSyncExternalStore(subscribe, currentTheme, serverSnapshot);
}
