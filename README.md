# familiar-web

Everything of [familiar](https://github.com/try-hard-factory/familiar) that
runs on a server rather than on a desktop. The app itself lives in its own
repository and does not depend on this one.

Two halves, deployed to two names:

| Directory | What it is | Where it is meant to run |
|---|---|---|
| [`backend/`](backend/) | `familiar-telemetry` — counts unique installs and launches | `telemetry.<domain>` |
| `frontend/` | the website, handbook, downloads, and public counter | `<domain>` |

The split into two names is what makes the frontend a cross-origin client
of the backend, which is why the public endpoint needs a CORS header the
token-protected one does not. See [`frontend/README.md`](frontend/README.md)
for what that costs and why it is still the chosen shape.

## Backend

```sh
cd backend
./build.sh release --test
./build/familiar-telemetry --port 8099 --db ./telemetry.db
```

`./build.sh --help` lists the modes (release, debug, ASan) and the rest;
it keeps one build directory per configuration and points
`compile_commands.json` at the last one it configured.

Needs OpenSSL and a C++20 compiler; Crow, SQLite and googletest are fetched
at configure time. [`backend/README.md`](backend/README.md) covers the
flags, the endpoints, what the database stores and — more to the point —
what it is built so as not to store.

## Frontend

The Next.js frontend exports static files. It includes the landing page,
downloads, handbook, release index, roadmap, privacy description, and public stats.
See [`frontend/README.md`](frontend/README.md) for its build and data flows.

## What the app is told to talk to

The desktop app has no address compiled in by default: a build that sets
nothing reports nothing. The endpoint is baked in at build time with
`-DFAMILIAR_TELEMETRY_URL=https://telemetry.<domain>/v1/launch`, and both
`--telemetry-url` and `FAMILIAR_TELEMETRY_URL` override it at runtime,
which is how you point a local build at a local server.

## Licence

GPL-3.0, same as the app.
