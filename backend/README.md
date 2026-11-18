# familiar-telemetry

Counts unique installs and launches of the desktop app. Its own CMake
project, separate from the desktop app: the app build never sees Crow, OpenSSL or
SQLite, and a distribution maintainer packaging the app never builds this.

## What it stores, and what it cannot

| Kept | Not kept |
|---|---|
| salted SHA-256 of the install id | the install id itself |
| first/last seen as a calendar day | any finer timestamp |
| last reported version | version history per install |
| per-day launch and new-install counts | IP addresses, anywhere |

The salt is generated on first run and lives in the database's own `meta`
table. **It is part of the backup set**: lose it and every install looks
new, because the hashes stop matching.

That shape is deliberate. The database answers "how many installs, how
many launches, which versions" and cannot answer "when was this person
using it". Counts are a **lower bound**, not a measurement: the endpoint
is open, so anyone can post an id, and the rate limiter only makes doing
that at scale inconvenient.

## Build

```sh
./build.sh release          # -> build/,       Release
./build.sh                  # -> build_debug/, Debug (the default)
./build.sh asan --test      # -> build_asan/,  ASan + UBSan, then run the suite
```

Arguments are recognised by what they are, not by position, so
`./build.sh asan clang ninja 8 --test` works and so does any subset of
it; `./build.sh --help` lists them. One directory per configuration, so
switching back and forth costs no rebuild. The script also points
`./compile_commands.json` at whichever one it configured last, which is
what clangd, ccls and clang-tidy read.

By hand, which is all the script does:

```sh
cmake -S backend -B backend/build -DCMAKE_BUILD_TYPE=Release
cmake --build backend/build -j
```

Needs network on the first configure (Crow, asio, SQLite,
nlohmann/json and GoogleTest come in via `FetchContent`, same mechanism
as in the app build) plus OpenSSL headers — `libssl-dev` on
Debian/Ubuntu, for SHA-256 and the salt's RNG.

## Tests

```sh
./build.sh --test                      # build, then run them
build_debug/telemetry-tests            # or run them on their own
```

`ctest --test-dir build_debug` works too, but registers the whole suite
as one test, so a failure tells you only that something failed. The
binary says which case did.

A separate binary, unlike the client's suite which is linked into the app
and run with `familiar -t`. Build it out with `./build.sh --no-tests`
(`-DTELEMETRY_BUILD_TESTS=OFF`).

The suite passes under ASan and UBSan — `./build.sh asan --test` — which
covers the hand-written address parsing in `netmask.cpp` and the raw
pointers handed to SQLite. The sanitiser flags land on the bundled
`sqlite3.c` as well; no suppression file is shipped, because nothing has
needed one.

Nothing in the suite opens a socket. Handlers are plain
`(request, deps) -> response` functions (see `src/handlers.h`), so every
status code is asserted by calling them directly, and each test gets its
own SQLite file in the temp directory.

The suite links `telemetry_core` **without** any HTTP backend and
supplies its own `make_server()` / `backend_name()` from
`tests/fake_backend.cpp`. That is deliberate: if a backend type ever
leaks out of `src/http/server_crow.cpp` into handler or database code,
the test build stops linking. It is the only automatic check that the
seam described under *Replacing the HTTP library* still holds.

Two tests exist because the bug they describe actually shipped and was
found by hand:

- `DbTest.FirstLaunchIsNewAndTheSecondIsNot` — `record_launch()`'s upsert
  uses `RETURNING`, which leaves the statement active; `COMMIT` then
  failed with "SQL statements in progress" and **every** valid report
  returned 500. Any passing call here would have failed before the
  statements were scoped to finalize first.
- `HandlersTest.WrongTypesAndMalformedBodiesAreAllBadRequests` — the
  field reads went through nlohmann's `value()`, which throws
  `json::type_error` when a key exists with the wrong type, so
  `{"schema":"1"}` answered 500 instead of 400. The test sends 26 bodies
  that are malformed, mistyped or incomplete and requires 400 from all of
  them, plus an empty database afterwards.

Both were re-checked by reintroducing the original defect and confirming
the tests fail, rather than by assuming they would.

## Run

```sh
./build/familiar-telemetry --port 8099 --db ./telemetry.db
```

The parent directory of `--db` is created if it is missing; SQLite's own
message for a missing directory is the unhelpful "unable to open database
file", so this one says which path it could not create.

`GET /v1/stats` is routed **only** when `FAMILIAR_TELEMETRY_STATS_TOKEN`
is set in the environment, and then requires that value in an
`Authorization: Bearer <token>` header. Unset means the route does not
exist at all, rather than existing and being guarded.

Binds `127.0.0.1` by default. Put a reverse proxy in front for TLS rather
than exposing it directly; the server speaks plain HTTP on purpose and
Crow's SSL support is left off.

```
--addr <address>     interface to bind (default: 127.0.0.1)
--port <port>        port (default: 8099)
--db <path>          SQLite file (default: familiar-telemetry.db)
--threads <n>        request threads (default: 2)
--rate-limit <n>     requests per IP per minute, 0 disables (default: 30)
--max-new-per-net <n> new installs per /24 or /48 per day, 0 disables
                      (default: 50)
--max-new-per-day <n> new installs per day in total, 0 disables
                      (default: 20000)
--public-rate-limit <n> the same, for GET /v1/public, counted in its own
                      bucket (default: 120)
--cache-seconds <n>  how long one /v1/public answer is reused, and the
                      max-age sent with it (default: 300)
--trust-proxy        take the client IP from X-Forwarded-For
-h, --help
```

`--trust-proxy` is off by default and should stay off unless a proxy you
control sets that header. Without a trusted proxy in front, any client
can send its own `X-Forwarded-For` and pick its own rate-limit bucket —
and with a CDN in front of `/v1/public`, every visitor also shares one
bucket, which is a reason to pass `--trust-proxy` there rather than to
raise `--public-rate-limit`.

## Demo data

`tools/seed-demo.py` fills a database with 75 days of plausible history
— four overlapping versions, a growth curve, the lot. The counter only
accepts reports dated today, so this is the only way to get a history
to look at:

```sh
./build/familiar-telemetry --db /tmp/demo.db --port 8099 & sleep 1 && kill %1
python3 tools/seed-demo.py /tmp/demo.db
./build/familiar-telemetry --db /tmp/demo.db --port 8099 --cache-seconds 0
FAMILIAR_TELEMETRY_STATS_TOKEN=dev ./build_debug/familiar-telemetry --port 8099 --db /tmp/tel/t.db --max-new-per-net 3 --max-new-per-day 10 --rate-limit 30
curl -sS -H 'Authorization: Bearer dev' http://127.0.0.1:8099/v1/stats | python3 -m json.tool
```

It keeps the two tables consistent with each other, which matters more
than it sounds: the server increments `daily.launches` and
`installs.launches` in one transaction, so their sums are equal in any
database a real deployment can produce. An earlier version of this
script generated them independently, and the dashboard correctly showed
two different totals for the same thing — which reads as a bug in the
dashboard.

## Checking it end to end, locally

With nothing but curl — no app build needed:

```sh
FAMILIAR_TELEMETRY_STATS_TOKEN=dev \
  ./build/familiar-telemetry --port 8213 --db /tmp/tel-check/t.db &

curl -sS http://127.0.0.1:8213/healthz
# {"backend":"crow","status":"ok"}

ID="$(uuidgen | tr 'A-Z' 'a-z')"
curl -sS -o /dev/null -w '%{http_code}\n' -X POST \
  http://127.0.0.1:8213/v1/launch \
  -H 'Content-Type: application/json' \
  -d "{\"schema\":1,\"install_id\":\"$ID\",\"version\":\"0.0.17\"}"
# 204

curl -sS -H 'Authorization: Bearer dev' http://127.0.0.1:8213/v1/stats
```

Posting the same id twice gives `reporting_days: 2` and
`new_installs: 1` — that difference is the whole point of the schema. Without the header the
same request answers `401`.

With the real app, from the desktop repository:

```sh
FAMILIAR_TELEMETRY_URL=http://127.0.0.1:8213/v1/launch \
  ./build/familiar --settings /tmp/tel-check/settings.json
```

The environment variable beats whatever address was compiled in, so a
release build can be pointed at a local server without rebuilding it. A
throwaway `--settings` path keeps the experiment out of your real config;
the file and its directories are created on first save.

Two things make a second launch look broken when it isn't:

- **One report per calendar day.** The date is written *before* the reply
  arrives, deliberately — recording only successes retries on every
  launch while a server is down. To report again the same day, drop that
  one key: `jq 'del(.Telemetry.last_sent_date)' settings.json`.
- **Do not delete `settings.json` to reset it.** That also drops
  `consent_asked`, so the first-run consent dialog comes back and the
  launch you were testing never happens.

`familiar -t` runs the app's test suite and never reports, whatever the
settings say — `suppression_reason()` checks test mode last precisely so
that this stays a property of the function rather than of `main()`.

## Abuse, and the limits of an open counter

The endpoint takes no credentials, which is the point: a counter that
authenticates clients is no longer anonymous. The consequence is that
anyone can post invented install ids, so the published numbers are a
**lower bound**, not a measurement. That is a property of the design, not
a gap to be closed later.

Three things bound the damage.

**Requests per address** - `--rate-limit`, 30/min by default, per client
address, in memory (`RateLimiter`). Bounds load. It does **not** bound
inflation: one machine can hold an entire IPv6 /64, so a per-address
limit puts no ceiling on how many distinct ids one person can register.

**New installs per network** - `--max-new-per-net`, 50/day by default,
per /24 or /48 (`NetBudget`, `netmask.h`). This is the one that bounds
inflation, and with it the disk: every accepted new install is a row that
lives forever. A returning install is never affected, since it creates no
row and cannot inflate anything.

Its keys live in memory and nowhere else. A network prefix still names up
to 256 machines, so storing one would contradict what the client's
consent dialog says this server keeps. The price of that choice is that a
restart hands out fresh budgets.

**New installs per day, in total** - `--max-new-per-day`, 20000 by
default. The backstop for the above, since a restart resets per-network
budgets and a wide enough spread of source networks never hits one. It is
checked against the `daily` table, so enforcing it stores nothing about
the sender.

A refused new install still answers **204**. A distinct status would tell
whoever is probing exactly where the cap sits. The operator sees refusals
without any extra bookkeeping: `reporting_days` climbs while
`new_installs` stays flat, both already in `/v1/stats`. `tracked_networks` there is how
many prefixes the budget currently holds - a count, never the prefixes.

Set any of the three to `0` to disable it.

None of this stops a determined attacker with many networks, and it is
not meant to. What it does is make inflation cost real address space
instead of a loop, and put a hard ceiling on how far the database can
grow on a stranger's word. Everything above the application - hiding the
origin behind a proxy, locking the firewall to that proxy's ranges, L3/L4
filtering - is deployment rather than code, and belongs in front of this.

## Endpoints

### `POST /v1/launch`

```json
{"schema": 1, "install_id": "<lowercase uuid>", "version": "0.0.17"}
```

`204` on success, with no body. `400` for anything malformed — including
a field of the wrong JSON type — `413` over 2048 bytes, `429` when rate
limited, `500` only for a genuine server fault.

Unknown extra fields are ignored, so a newer client can add one without a
server change. Bumping `schema` is for changes that are not
backward-compatible; the server accepts exactly `1`.

### `GET /v1/stats`

Needs `Authorization: Bearer <token>` matching
`FAMILIAR_TELEMETRY_STATS_TOKEN`. **Not routed at all** when that
variable is unset, so forgetting it cannot leave the numbers public.

```sh
FAMILIAR_TELEMETRY_STATS_TOKEN=$(openssl rand -hex 32) \
  backend/build/familiar-telemetry --db ./telemetry.db

curl -H "Authorization: Bearer $FAMILIAR_TELEMETRY_STATS_TOKEN" \
  http://127.0.0.1:8099/v1/stats
```

Both endpoints answer in the same shape, described under
[`GET /v1/public`](#get-v1public) below; `/v1/stats` adds
`tracked_networks` to it.

### `GET /v1/public`

The same aggregate as `/v1/stats` minus `tracked_networks`, with no
token and `Access-Control-Allow-Origin: *`. `304` when the request
carries a matching `If-None-Match`. Cached for `--cache-seconds` and
served with the matching `Cache-Control`, so a CDN absorbs the traffic
and SQLite is read once per window however many people are looking.

```json
{"schema": 2, "generated": "2026-11-11",
 "total_installs": 756, "total_reports": 5126, "active_installs_30d": 485,
 "installs_by_current_version": [{"version": "0.1.0", "installs": 328}],
 "daily": [{"day": "2026-11-11", "version": "0.1.0",
            "reporting_days": 61, "new_installs": 9}]}
```

| Field | What it answers | Can it go down? |
|---|---|---|
| `total_installs` | how many installs have ever reported | no |
| `total_reports` | how many reports have ever arrived | no |
| `active_installs_30d` | how many reported in the last 30 days | **yes** |
| `installs_by_current_version` | where every install is **now**, by the version it reported last | an entry disappears when nobody is left on that version |
| `daily` | what happened on each day: one entry per (day, version) | no — a past day is never rewritten |

The two arrays are different kinds of thing, and conflating them is the
easiest mistake to make here. `installs_by_current_version` is a
**snapshot**: an install moves from one entry to another when it
updates, the entries always sum to `total_installs`, and there is no
history in it at all. `daily` is a **ledger**: entries accumulate
during their day and are frozen afterwards, and one day can carry
several entries — one per version that reported that day.

`reporting_days` counts days on which an install reported, not times the
application was opened: a client reports at most once per calendar day
however often it is started. It was called `launches` until the name
misled the person who wrote the server, which is as clear a verdict on a
name as it gets. The database column keeps the old name; this is the
vocabulary other people read.

`schema` is the shape of the ANSWER, not of the report the server
accepts — those are separate numbers. It went to `2` with the rename
above: a consumer pinned to `1` is better off refusing than reading
`launches` out of a body that no longer has one.

**Why this exists rather than letting a page call `/v1/stats`.** A
public page runs in the visitor's browser, so a token shipped with it is
published with it — and it would hand out the privileged endpoint, not
just the figures. It also would not work: a request carrying an
`Authorization` header is not a CORS *simple request*, so the browser
sends a preflight first. Crow answers `OPTIONS` by itself with
`204 Allow: OPTIONS, HEAD, GET` and no `Access-Control-*` headers at
all, so the browser refuses the real request. Making that path work
would mean putting CORS headers on the token-protected endpoint, which
is strictly more exposure than serving public figures publicly.

Open CORS rather than one pinned origin because the data is public, the
caller sends no cookies and no credentials, and an exact origin breaks
`www.`, a staging host and a frontend served from `localhost` while it
is being written.

### `GET /healthz`

`{"status":"ok","backend":"crow"}`.

## Replacing the HTTP library

`src/http/server.h` is the seam. It defines `Request`, `Response` and
`Server`, and no file above it includes a backend header — which is also
why JSON is nlohmann rather than Crow's own `crow::json`, since that type
would otherwise appear in every handler signature.

`src/http/server_crow.cpp` is the only translation unit that knows Crow
exists. To swap:

1. add `src/http/server_<name>.cpp` implementing `make_server()` and
   `backend_name()`;
2. add a branch for it in `CMakeLists.txt` next to the `crow` one;
3. build with `-DTELEMETRY_HTTP_BACKEND=<name>`.

Handlers, database code and `main()` stay untouched.

### Crow's lifecycle, as measured

`server_crow.cpp` checks whether the port can be bound **before**
starting Crow, which looks redundant but is not. All three of these were
reproduced by hand, not assumed:

- `run()` does not throw on a failed bind. It logs `Failed to bind to …
  Address already in use`, returns normally, and a `try`/`catch` around
  it reports success — a second instance on a taken port exited `0`.
- `wait_for_server_start()` does not help. `app::run()` calls
  `notify_server_start()` *before* constructing the acceptor, and
  `http_server::wait_for_start()` leaves its wait loop on
  `startup_failed_` too, returning `cv_status::no_timeout` either way.
- `run_async()` plus "has `run()` returned yet" is worse: under
  `run_async` the task completed ~200 ms into a perfectly healthy
  server, so that signal reports failure for every successful start.

The bind happens in `http_server`'s constructor, so by the time any of
those could be consulted the outcome is already decided.

## Schema

```sql
meta(key, value)                      -- schema_version, install_id_salt
installs(id_hash PK, first_seen, last_seen, last_version, launches)
daily(day, version, launches, new_installs, PRIMARY KEY(day, version))
```

`STRICT` tables, WAL journal. `schema_version` is checked on open and the
server refuses a database written by a newer build rather than guessing.
