#!/usr/bin/env python3
"""Fill a telemetry database with plausible demo data.

For working on anything that DRAWS these numbers: the counter only
accepts reports dated today, so a realistic history cannot be produced
through the HTTP endpoint.

    ./build/familiar-telemetry --db /tmp/demo.db --port 8099 &   # schema
    sleep 1 && kill %1
    python3 tools/seed-demo.py /tmp/demo.db
    ./build/familiar-telemetry --db /tmp/demo.db --port 8099 --cache-seconds 0

The two tables are kept CONSISTENT with each other on purpose: the
server increments daily.launches and installs.launches in one
transaction, so sum(daily.launches) == sum(installs.launches) and
sum(daily.new_installs) == count(installs). Generating them
independently - which this script did at first - produces a database
that no real deployment can reach, and then a dashboard that correctly
shows two different totals for the same thing, which reads as a bug in
the dashboard.
"""

import datetime
import hashlib
import random
import sqlite3
import sys

RELEASES = [("0.0.14", 0), ("0.0.15", 18), ("0.0.16", 40), ("0.1.0", 61)]
DAYS = 75


def main(path: str) -> None:
    con = sqlite3.connect(path)
    cur = con.cursor()
    random.seed(7)

    today = datetime.date.today()
    start = today - datetime.timedelta(days=DAYS - 1)

    day = start
    installs = 0
    reports = 0
    while day <= today:
        offset = (day - start).days
        live = [name for name, at in RELEASES if at <= offset]
        weights = [1] * len(live)
        weights[-1] = 6
        if len(live) > 1:
            weights[-2] = 3

        total = max(1, int(8 + offset * 1.6 + random.randint(-3, 6)))
        new = max(0, round(total * 0.14) + random.randint(-1, 2))

        for name, weight in zip(live, weights):
            launches = round(total * weight / sum(weights))
            if not launches:
                continue
            reports += launches
            cur.execute(
                "INSERT OR REPLACE INTO daily(day, version, launches, new_installs)"
                " VALUES (?,?,?,?)",
                (day.isoformat(), name, launches, new if name == live[-1] else 0),
            )
        installs += new
        day += datetime.timedelta(days=1)

    # Spread the same report total across the install rows, so the two
    # tables agree the way the server would have left them.
    per_install, remainder = divmod(reports, installs)
    for index in range(installs):
        first = start + datetime.timedelta(days=random.randint(0, DAYS - 1))
        last = min(today, first + datetime.timedelta(days=random.randint(0, 40)))
        fresh = last >= today - datetime.timedelta(days=14)
        version = (
            RELEASES[-1][0]
            if fresh
            else random.choice([name for name, _ in RELEASES[:-1]])
        )
        cur.execute(
            "INSERT OR REPLACE INTO installs"
            "(id_hash, first_seen, last_seen, last_version, launches)"
            " VALUES (?,?,?,?,?)",
            (
                hashlib.sha256(f"seed-{index}".encode()).hexdigest(),
                first.isoformat(),
                last.isoformat(),
                version,
                per_install + (1 if index < remainder else 0),
            ),
        )

    con.commit()
    print(f"{installs} installs, {reports} reports, {DAYS} days")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("usage: seed-demo.py <database>")
    main(sys.argv[1])
