# frontend

The project's website: landing page, downloads, handbook, release
index, roadmap, and the public install counter. Next.js, exported to
static files.

Built: the landing page, `/download`, `/stats`, the `/docs` handbook,
`/releases`, `/roadmap`, and `/privacy`. The handbook has eight chapters, a local
video tutorial, a chapter sidebar, page contents, and previous/next
navigation. Its source is `src/lib/handbook.tsx`, written from
`familiar/docs/features.md` and the current action registry. The
browser-ready video and poster are in `public/`; the original is not kept
in this repository.

The homepage uses a frame from the supplied tutorial to show the real
application. The MDX pipeline is configured but not used.

## Shape

**Static export** (`output: 'export'`). The site is files; nginx or a
CDN serves them. There is no Node process in production, nothing to
patch on the server, and the site cannot fall over independently of the
telemetry backend — which is the whole reason it is a separate thing
from `backend/`.

Two consequences worth stating up front, because they drive the two
data flows below: anything that must be fresh cannot be baked in at
build time, and anything baked in needs a trigger to rebuild.

## Stack

Versions below were read from the npm registry on 2026-11-11, not
remembered:

| Package | Version | Why |
|---|---|---|
| `next` | 16.4.6 | App Router, static export |
| `react`, `react-dom` | 19.3.1 | what that Next requires |
| `typescript` | see note | — |
| `tailwindcss` + `@tailwindcss/postcss` | 4.3.5 | styling; the palette lives in CSS variables so charts and chrome share one source |
| `recharts` | 3.10.1 | charts as SVG, not canvas: the text stays selectable, translatable and reachable by a screen reader |
| `@next/mdx` | 16.4.6 | reserved for possible future editorial pages |

**TypeScript note.** `latest` is now 7.0.2 — the rewritten compiler.
Whether Next 16's own types build cleanly under it is [Непроверено];
5.9.3 and 6.0.3 are both still published, so the fallback is one line in
`package.json` if 7 misbehaves.

## Routes

| Path | What it is |
|---|---|
| `/` | what the app is, screenshots, one download button for the visitor's OS |
| `/download` | every platform and format, requirements, checksums |
| `/docs`, `/docs/[slug]` | handbook chapters and tutorial |
| `/roadmap` | public product roadmap, rendered from `familiar/ROADMAP.md` at build time |
| `/releases` | index of published GitHub releases |
| `/stats` | the install counter |
| `/privacy` | plain-language privacy description based on `familiar/PRIVACY.md` |

## Where the data comes from

**Downloads — build time.** Release assets carry
the version in the filename (`familiar-0.0.17-x86_64.AppImage`), so
there is no permanent `/releases/latest/download/<name>` URL to hardcode.
The release list is read at build time. The site must be rebuilt and
deployed after a new release; that deployment trigger has not been wired
up yet. Build-time data keeps the links working with JavaScript disabled
and never touches the GitHub API from
a visitor's browser, where the unauthenticated limit is 60 requests an
hour per address.

During beta, `/download` links only the Windows Portable ZIP and Linux
AppImage from the newest published release, including pre-releases.
Other attached packages are shown disabled. macOS is marked coming soon.
All files remain available
on GitHub's release page. The website still needs a rebuild and deploy
after release assets have finished uploading before a new version appears.

**Changelogs — build time.** `/releases` renders each GitHub Release
description as Markdown. The client release workflow fills a new
description from `familiar/misc/LATEST_RELEASE_BODY`, so update that file
before tagging a version. Older descriptions can be edited on GitHub.
Like download links, changelogs change on the site after a rebuild and deploy.

**Roadmap — build time.** `/roadmap` reads `familiar/ROADMAP.md` from the
client repository's `main` branch and renders it as Markdown. Push changes
to that file before rebuilding the website. For a local preview of unpushed
edits, set `FAMILIAR_ROADMAP_FILE` to the absolute path of the local file.

**The counter — in the browser, at view time.** `/stats` fetches
`/v1/public` from the same origin in production: public JSON, cached
five minutes with an `ETag`. Baking those numbers in at build time would
freeze them between deploys, which is the one thing a counter must not
do.

`fixtures/public-sample.json` is a real response from that endpoint (75
days, four overlapping versions), so `/stats` can be built and looked at
without a running backend.

## Running it

```sh
cd frontend
npm install
npm run dev     # http://localhost:3000
npm run build   # static output in out/
npm run lint
```

`/stats` reads the counter in the browser, so to see it with data:

```sh
# in the backend: create the schema, seed 75 days of plausible data,
# then serve it with the cache off so every reload re-reads
cd ../backend
./build/familiar-telemetry --db /tmp/demo.db --port 8099 & sleep 1 && kill %1
python3 tools/seed-demo.py /tmp/demo.db
./build/familiar-telemetry --db /tmp/demo.db --port 8099 --cache-seconds 0
```

The default `NEXT_PUBLIC_TELEMETRY_URL` already points at
`http://127.0.0.1:8099/v1/public`.

## Themes

Two, switched by the control in the header and remembered in
`localStorage`; with no choice stored the operating system decides. A
script in `<head>` stamps the stored choice before the first paint —
without it a chosen theme flashes the other one on every load.

Colours are **named for their job** (`bg-page`, `text-ink`, `bg-accent`)
rather than for a colour, because a class called `bg-night-900` that
turns cream in the light theme is a lie someone eventually believes.
The palette itself is measured from the application's icon: cat black,
moon cream, slate blue, teal eyes. Contrast ratios are computed and
written down in `src/app/globals.css`; the icon's own teal manages only
2.6:1 on the light page, which is why the light accent is a darker step
of it rather than the same hex.

Anything drawn with real colour values instead of tokens — the charts,
which are SVG — reads the current theme through `useTheme()`.

## The counter page

`/stats` fetches `/v1/public` when it loads, so the numbers are never
older than the backend's own five-minute cache.

The page is in two bands, and the split is the important part. **Above**
the controls are the figures the server computes over the whole history
— total installs, active installs, versions seen, and the by-version
chart, which is a snapshot of where everyone is now rather than a
history. A window cannot be applied to any of them after the fact.
**Below** the controls, everything answers to them: the two scoped
figures, all three time charts and the table.

That is why there is no total report count in the top band. It appears
once, under the controls, carrying the window it belongs to — two tiles
reading "Reports, all time" with different numbers is how a dashboard
loses a reader's trust.

Period is 30 days / 90 days / 12 months / all, defaulting to 90: a
month hides both seasonality and the moment a release landed, and a
year is three quarters empty for a young project. The version dropdown
scopes the same region; the by-version chart is not filtered but
**emphasised**, because the chart whose job is comparing versions would
otherwise be a single bar with nothing to compare it to.

Both choices live in the address (`/stats/#v=0.0.16&r=30`), so a view
of one release over one window is a link somebody can send.

**Installs over time** is a running total of `new_installs`, computed
over the whole history before any window is applied — a 30-day view of
a two-year-old project has to start the curve where the project
actually is. It is exact rather than an estimate: the server increments
`new_installs` only when it creates an install row, so the curve's last
point equals the headline figure.

Chart colours are a palette whose adjacent pairs were checked with a
colour-vision-deficiency validator rather than by eye, in both themes;
the order of the slots is the safety mechanism, not decoration. See
`src/lib/chart-palette.ts`.

## Still open

- **Hosting.** Cloudflare Pages or nginx on the same Hetzner box. The
  output is the same either way, so this can be decided at deploy time.
- **Screenshots.** The homepage has a frame from the tutorial. Dedicated
  release screenshots are still on the pre-release checklist.
