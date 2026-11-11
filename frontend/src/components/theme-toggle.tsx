"use client";

import { useTheme } from "@/components/use-theme";

export type Theme = "light" | "dark";

/** What the page is showing right now, however it got that way. */
export function currentTheme(): Theme {
  const stamped = document.documentElement.dataset.theme;
  if (stamped === "light" || stamped === "dark") return stamped;
  return window.matchMedia("(prefers-color-scheme: light)").matches
    ? "light"
    : "dark";
}

/**
 * Runs before the first paint, from the document head: without it the
 * page renders in the OS theme and then jumps to the chosen one, which
 * is the flash every theme toggle is judged by.
 *
 * It only stamps an EXPLICIT choice. With nothing stored, no attribute
 * is set and the CSS media query decides - so a viewer who never
 * touched the toggle keeps following their system when it changes.
 */
export const THEME_SCRIPT = `(function(){try{var t=localStorage.getItem("theme");if(t==="light"||t==="dark"){document.documentElement.dataset.theme=t}}catch(e){}})()`;

function SunIcon() {
  return (
    <svg viewBox="0 0 24 24" className="h-[18px] w-[18px]" aria-hidden>
      <circle cx="12" cy="12" r="4.2" fill="currentColor" />
      {[0, 45, 90, 135, 180, 225, 270, 315].map((angle) => (
        <rect
          key={angle}
          x="11.25"
          y="1.6"
          width="1.5"
          height="3.4"
          rx="0.75"
          fill="currentColor"
          transform={`rotate(${angle} 12 12)`}
        />
      ))}
    </svg>
  );
}

function MoonIcon() {
  return (
    <svg viewBox="0 0 24 24" className="h-[18px] w-[18px]" aria-hidden>
      <path
        d="M20.5 14.3A8.5 8.5 0 0 1 9.7 3.5a8.5 8.5 0 1 0 10.8 10.8Z"
        fill="currentColor"
      />
    </svg>
  );
}

export function ThemeToggle() {
  // No state of its own: the theme lives on the <html> element, and
  // useTheme watches it. Writing the attribute below is therefore the
  // whole update - the re-render follows from the observer.
  const theme = useTheme();

  function toggle() {
    const next: Theme = theme === "dark" ? "light" : "dark";
    document.documentElement.dataset.theme = next;
    try {
      localStorage.setItem("theme", next);
    } catch {
      // Private mode, or storage turned off. The page still switches;
      // it just will not remember.
    }
  }

  return (
    <button
      type="button"
      onClick={toggle}
      aria-label={
        theme === "light" ? "Switch to the dark theme" : "Switch to the light theme"
      }
      title="Switch theme"
      className="rounded-lg border border-line p-1.5 text-ink-2 transition-colors hover:bg-surface-2 hover:text-ink"
    >
      {theme === "light" ? <MoonIcon /> : <SunIcon />}
    </button>
  );
}
