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
   manually. The GHCR packages remain private. Create a GitHub personal
   access token (classic) with only `read:packages`; the account that owns
   it must have read access to both packages. Authenticate on the VPS
   interactively, using a root-only config directory:

   ```sh
   install -d -m 0700 /opt/familiar/docker-auth
   docker --config /opt/familiar/docker-auth login ghcr.io -u YOUR_GITHUB_USERNAME
   chmod 600 /opt/familiar/docker-auth/config.json
   ```

   Paste the token when Docker prompts for `Password`; the input is hidden.
   Never put the token directly in a command or send it in a message.
   Docker stores it in `config.json` as base64 unless a credential helper
   is configured, so keep this directory restricted to root. The systemd
   service sets `DOCKER_CONFIG` to the same directory when it pulls.
4. Copy `compose.yaml` to `/opt/familiar/compose.yaml` on the VPS, then run:

   ```sh
   docker --config /opt/familiar/docker-auth compose -f /opt/familiar/compose.yaml pull
   docker --config /opt/familiar/docker-auth compose -f /opt/familiar/compose.yaml up -d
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
`journalctl -u familiar-update.service -n 50 --no-pager`. Renew the
read-only token before it expires, then repeat `docker login` with the new
token in the same config directory.

The site image is built with `NEXT_PUBLIC_SITE_URL` set to the live domain
and `NEXT_PUBLIC_TELEMETRY_URL` set to `/v1/public`. Release links and
changelogs are fetched from GitHub during this build, using the workflow's
token as a BuildKit secret. A client release therefore needs a new site
image, and that is automatic: `notify-site.yml` in the client repository
waits for a published release's packaging to upload its assets, then sends
a `familiar-release` repository dispatch here, which rebuilds and pushes
both images. The VPS timer deploys them within 15 minutes, so a release
reaches the site in roughly one tick without anyone starting a workflow.

That dispatch needs a token the client repository can use on this one:
`GITHUB_TOKEN` cannot cross repositories. Create a fine-grained personal
access token scoped to `try-hard-factory/familiar-web` alone with
**Contents: write**, and add it to the client repository's secrets as
`SITE_DISPATCH_TOKEN`. Without it the release workflow fails with a
message saying so, and the site can still be rebuilt by running this
workflow manually.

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
