# familiar-app.net deployment

`site.Dockerfile` builds the static Next.js export and puts it in Caddy.
`telemetry.Dockerfile` builds the C++ API. Compose publishes only Caddy's
HTTP and HTTPS ports. Caddy serves the site, redirects `www` to the root
domain, and proxies `/v1/launch` and `/v1/public` to telemetry. The
token-protected `/v1/stats` route is not exposed by Caddy; the backend
does not enable it unless a token is configured.

## First deployment

1. Point the root and `www` A records to the VPS. Both are currently set
   to `5.39.220.125` at Porkbun.
2. Install Docker Engine and the Compose plugin on Ubuntu 24.04 using
   [Docker's official instructions](https://docs.docker.com/engine/install/ubuntu/).
   Allow inbound TCP 80 and 443 (and UDP 443 if using HTTP/3). Keep SSH open.
3. Publish both images with the `Publish site and telemetry images` GitHub
   Actions workflow. It runs on pushes to `master` and can also be started
   manually. Before an anonymous `docker compose pull`, make the two GHCR
   packages public in GitHub's package settings. They are private when
   first published. Alternatively, authenticate Docker to GHCR on the VPS
   with a read-only package token.
4. Copy `compose.yaml` to `/opt/familiar/compose.yaml` on the VPS, then run:

   ```sh
   docker compose -f /opt/familiar/compose.yaml pull
   docker compose -f /opt/familiar/compose.yaml up -d
   docker compose -f /opt/familiar/compose.yaml ps
   ```

5. Check `https://familiar-app.net/` and
   `https://familiar-app.net/v1/public`. Caddy obtains and renews its TLS
   certificates automatically; its data lives in `caddy_data`.

## Automatic image updates

After the first successful deployment, copy `familiar-update.service` and
`familiar-update.timer` to `/etc/systemd/system/` on the VPS. Then run:

```sh
systemctl daemon-reload
systemctl enable --now familiar-update.timer
systemctl list-timers familiar-update.timer
```

The timer checks GHCR every 15 minutes. `docker compose pull` downloads
new image versions, and `docker compose up -d` recreates only containers
whose images changed, keeping all three named volumes. View a run with
`journalctl -u familiar-update.service -n 50 --no-pager`. The GHCR images
must be public or Docker must already be authenticated on the VPS.

The site image is built with `NEXT_PUBLIC_SITE_URL` set to the live domain
and `NEXT_PUBLIC_TELEMETRY_URL` set to `/v1/public`. Release links and
changelogs are fetched from GitHub during this build, using the workflow's
token as a BuildKit secret. A client release therefore needs a new site
image. The workflow accepts a `familiar-release` repository dispatch event;
until the client repository sends it, run the workflow manually after a
release is published.

## Updates and data

Both images have `latest` and commit-SHA tags. The timer deploys the
`latest` tags automatically. Keep the `telemetry_data` volume:
it contains the SQLite database, including the install-ID hashing salt.
Back up that database off the VPS before collecting real telemetry; an
image update does not replace the volume, but a lost volume cannot be
reconstructed from release artifacts. `backup-telemetry.sh` makes a
consistent SQLite backup in `/opt/familiar/backups/`; copy the result
to another machine or storage service. A copy left only on the VPS will
be lost with the VPS.

Build desktop releases with
`FAMILIAR_TELEMETRY_URL=https://familiar-app.net/v1/launch` so the app
sends reports to this deployment.
