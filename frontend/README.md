# frontend

Not built yet. This file is the design as it stood when the backend was
split out, so none of it has to be re-derived later.

## What it shows

One page: pick a version, see per-day bars for that version — installs
and launches side by side. Nothing else is on offer, because nothing else
is in the database: the backend keeps per-day counts per version and no
per-install history at all, by design.

The page has to say, in its own words, that the numbers are a **lower
bound**. The endpoint is open, so anyone can post an install id; the
limits in the backend make inflating the count inconvenient, not
impossible. A chart that implies measurement would be a lie about data
that cannot support it.

## What the backend still needs for this

Three changes, none of them large, all of them in `backend/`:

1. **A public endpoint.** `GET /v1/public`, aggregate rows only, no token.
   `GET /v1/stats` keeps its token and must not grow a CORS header: it is
   the one that answers questions the public endpoint deliberately does
   not.
2. **Response headers.** `http::Response` is `status`, `contentType` and
   `body` and has no header map, so neither header below can be set today.
   Adding a `HeaderMap headers` field to it, with the Crow adapter writing
   them out, is a change at the seam and pays for itself the first time
   any other header is wanted.
3. **Those two headers, on the public endpoint only:**
   - `Access-Control-Allow-Origin: *`. The data is public, the client
     sends no cookies and no credentials, and pinning one exact origin
     breaks `www.`, staging and a frontend served from `localhost`
     during development. CORS protects the viewer's browser from a third
     party reading *their* private data; on an endpoint with no private
     data it protects nothing, so the restrictive form buys nothing and
     costs flexibility.
   - `Cache-Control: public, max-age=300`. This matters more than the
     CORS header: with a CDN in front, the page's traffic terminates at
     the edge and SQLite is read once per five minutes no matter how many
     people open the page. Without it, every visitor is a query.

   A plain `GET` with no custom request headers is a CORS "simple
   request", so no `OPTIONS` route and no preflight handling is needed.
4. **Rate limiting on the public endpoint.** The limiter currently guards
   `/v1/launch` only; `/v1/stats` relies on its token instead. Behind the
   cache this is a second line rather than the first one, but an
   uncached path to the database should not exist.

## Deliberately still open

- **Scope.** If "frontend" grows into the project's website — downloads,
  screenshots, documentation — that is a different thing from a stats
  page, and arguably a different repository. The directory works either
  way; the naming does not.
- **Hosting.** Static output can go on a CDN's pages product for free, or
  be served by the backend binary itself. Serving it from the backend was
  the original plan precisely because same-origin needs no CORS at all;
  two names was chosen afterwards, and the build output does not care.
- **Toolchain.** The chart was planned as hand-written SVG with no npm
  dependency and no CDN script, which keeps the page auditable and means
  it cannot break because something upstream moved. If a framework gets
  pulled in later, that reasoning is what it has to beat.
