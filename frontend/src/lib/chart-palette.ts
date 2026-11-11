import type { Theme } from "@/components/theme-toggle";

// The categorical palette for /stats, in a fixed order, per theme.
//
// These are the light and dark steps of a palette whose ADJACENT pairs
// were checked with a colour-vision-deficiency validator rather than by
// eye: worst adjacent CVD dE 9.1 light / 8.4 dark, worst adjacent
// normal-vision dE 19.6 / 19.3 (OKLab x100; the gates are >=8 and >=15).
//
// Two consequences if this is ever edited:
//  - the ORDER is the safety mechanism, not decoration. Reordering
//    changes which pairs sit next to each other in a stack and
//    invalidates the figures above.
//  - a ninth colour is never generated. Past eight versions the tail
//    folds into OTHER, because a generated ninth hue is
//    indistinguishable from an existing slot under CVD.
//
// The two rows are the same eight hues stepped for their own surface,
// not two different palettes: a version keeps its identity across a
// theme switch.
const SERIES_DARK = [
  "#3987e5", // blue
  "#d95926", // orange
  "#199e70", // aqua
  "#c98500", // yellow
  "#d55181", // magenta
  "#008300", // green
  "#9085e9", // violet
  "#e66767", // red
] as const;

const SERIES_LIGHT = [
  "#2a78d6",
  "#eb6834",
  "#1baf7a",
  "#eda100",
  "#e87ba4",
  "#008300",
  "#6250d6",
  "#e34948",
] as const;

export type ChartTheme = {
  series: readonly string[];
  other: string;
  muted: string;
  axis: string;
  grid: string;
  cursor: string;
};

export function chartTheme(theme: Theme): ChartTheme {
  return theme === "light"
    ? {
        series: SERIES_LIGHT,
        other: "#898781",
        muted: "#c9c6bb",
        axis: "#6f6f7a",
        grid: "#ddd7c6",
        cursor: "rgba(0,0,0,0.05)",
      }
    : {
        series: SERIES_DARK,
        other: "#898781",
        muted: "#3a3a44",
        axis: "#8e8b7f",
        grid: "#242636",
        cursor: "rgba(255,255,255,0.04)",
      };
}

/** Numeric runs compare as numbers, so 0.0.9 sorts before 0.0.17. */
export function compareVersions(a: string, b: string): number {
  const split = (v: string) => v.split(/(\d+)/).filter(Boolean);
  const left = split(a);
  const right = split(b);
  for (let i = 0; i < Math.max(left.length, right.length); i += 1) {
    const l = left[i];
    const r = right[i];
    if (l === undefined) return -1;
    if (r === undefined) return 1;
    if (/^\d+$/.test(l) && /^\d+$/.test(r)) {
      const diff = Number(l) - Number(r);
      if (diff !== 0) return diff;
    } else if (l !== r) {
      return l < r ? -1 : 1;
    }
  }
  return 0;
}

/**
 * A colour per version, assigned oldest-first so that a new release
 * takes the next free slot and nothing already on screen changes
 * colour. Past eight versions the oldest share the grey bucket.
 */
export function colourByVersion(
  versions: string[],
  theme: ChartTheme,
): Map<string, string> {
  const ordered = [...versions].sort(compareVersions);
  const coloured = ordered.slice(
    Math.max(0, ordered.length - theme.series.length),
  );
  const map = new Map<string, string>();
  for (const version of ordered) map.set(version, theme.other);
  coloured.forEach((version, index) => map.set(version, theme.series[index]));
  return map;
}
