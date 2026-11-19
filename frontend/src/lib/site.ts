// The handful of strings that change when the project gets a domain.
//
// Both are overridable through the environment so a preview deploy, a
// staging host and a developer's laptop do not need a code change - and
// so that the day the real domain exists, it is one variable in CI
// rather than a search across the tree.

export const SITE_NAME = "Familiar";

// Taken from the application's own desktop entry, not invented here.
export const SITE_TAGLINE = "Reference board for 2D/3D artists";

export const SITE_DESCRIPTION =
  "A canvas for collecting, arranging and annotating reference images. " +
  "Free and open source for Linux and Windows. macOS (Apple Silicon) is coming soon.";

// PLACEHOLDER: no domain is registered yet. Used for absolute URLs in
// metadata (Open Graph, sitemap); a wrong value here shows up as broken
// preview cards, not as a broken page.
export const SITE_URL =
  process.env.NEXT_PUBLIC_SITE_URL ?? "https://familiar.example";

// PLACEHOLDER: the telemetry backend is not deployed yet. /stats reads
// this at view time in the visitor's browser.
export const TELEMETRY_URL =
  process.env.NEXT_PUBLIC_TELEMETRY_URL ?? "http://127.0.0.1:8099/v1/public";

export const REPO_URL = "https://github.com/try-hard-factory/familiar";
export const ISSUES_URL = `${REPO_URL}/issues`;
export const LICENSE = "GPL-3.0-or-later";
export const LAVA_URL = "https://app.lava.top/familiar-app";
export const BOOSTY_URL = "https://boosty.to/familiarapp/donate";
