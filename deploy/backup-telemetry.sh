#!/usr/bin/env bash
set -euo pipefail

compose_path="${1:-/opt/familiar/compose.yaml}"
backup_dir="${2:-/opt/familiar/backups}"
backup_stamp="$(date -u +%Y%m%dT%H%M%SZ)"
backup_name="telemetry-${backup_stamp}.db"

umask 077
mkdir -p "$backup_dir"

# SQLite's online backup produces a consistent copy while telemetry is running.
docker compose -f "$compose_path" exec -T telemetry \
    sqlite3 /data/telemetry.db ".backup /data/$backup_name"

container_id="$(docker compose -f "$compose_path" ps -q telemetry)"
docker cp "$container_id:/data/$backup_name" "$backup_dir/$backup_name"
docker compose -f "$compose_path" exec -T telemetry rm "/data/$backup_name"

printf 'Saved %s\n' "$backup_dir/$backup_name"
printf 'Copy this file off the VPS; it contains the database and hashing salt.\n'
