# familiar-web

Everything of [familiar](https://github.com/try-hard-factory/familiar) that
runs on a server rather than on a desktop. The app itself lives in its own
repository and does not depend on this one.

Two halves, served through one public name:

| Directory | What it is | Where it is meant to run |
|---|---|---|
| [`backend/`](backend/) | `familiar-telemetry` — counts unique installs and launches | `familiar-app.net/v1/` behind Caddy |
| `frontend/` | the website, handbook, downloads, and public counter | `familiar-app.net` |

[`deploy/`](deploy/) contains the Docker images, Compose stack, and Caddy
configuration. Only Caddy exposes ports; telemetry has no public container port.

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
`-DFAMILIAR_TELEMETRY_URL=https://familiar-app.net/v1/launch`, and both
`--telemetry-url` and `FAMILIAR_TELEMETRY_URL` override it at runtime,
which is how you point a local build at a local server.

## Licence

GPL-3.0, same as the app.
