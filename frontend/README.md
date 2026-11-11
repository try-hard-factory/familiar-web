# frontend

The project's website: landing page, downloads, documentation, release
notes, blog, and the public install counter. Next.js, exported to
static files.

Built so far: the landing page, `/download` and `/stats`. `/docs`,
`/releases` and `/blog` exist as "in progress" pages — a link in our own
navigation that 404s reads as a broken site rather than an unfinished
one, and each of them points at the nearest thing that already exists.
The MDX pipeline is configured and unused until they have content.

`/privacy` is linked from the footer and does **not** exist yet. It is
not a placeholder candidate: it is the page the application's own
consent dialog refers to, and a page about what is collected has to be
right rather than present.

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
| `@next/mdx` | 16.4.6 | docs, blog and release notes as files in the repo, no CMS |

**TypeScript note.** `latest` is now 7.0.2 — the rewritten compiler.
Whether Next 16's own types build cleanly under it is [Непроверено];
5.9.3 and 6.0.3 are both still published, so the fallback is one line in
`package.json` if 7 misbehaves.

## Routes

| Path | What it is |
|---|---|
| `/` | what the app is, screenshots, one download button for the visitor's OS |
| `/download` | every platform and format, requirements, checksums |
| `/docs`, `/docs/[...slug]` | documentation, MDX |
| `/blog`, `/blog/[slug]` | blog, MDX |
| `/releases` | release notes |
| `/stats` | the install counter |
| `/privacy` | privacy policy — needed anyway by the `NOTE FOR REVIEW` marker in the app's consent dialog |

## Where the data comes from

**Downloads — build time, with a rebuild trigger.** Release assets carry
the version in the filename (`familiar-0.0.17-x86_64.AppImage`), so
there is no permanent `/releases/latest/download/<name>` URL to hardcode.
The release list is read at build time and a GitHub Action rebuilds the
site on `release: published`. That keeps the links correct, keeps them
working with JavaScript disabled, and never touches the GitHub API from
a visitor's browser, where the unauthenticated limit is 60 requests an
hour per address.

Platform coverage as of `v0.0.17`: Windows `.msi` and `.zip`; macOS
`.dmg` **arm64 only** — there is no Intel build, and the page has to say
so rather than let an Intel Mac download something that will not run;
Linux `.AppImage`, `.deb`, `.rpm`, `.tar.gz`, `.snap`, `.flatpak`.

**The counter — in the browser, at view time.** `/stats` fetches
`https://telemetry.<domain>/v1/public`: public JSON, CORS open, cached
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
- **Screenshots.** The app's own screenshots do not exist yet (they are
  on the pre-release checklist). The landing page keeps slots for them.
