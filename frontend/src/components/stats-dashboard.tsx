"use client";

import { useEffect, useMemo, useState } from "react";
import {
  Area,
  AreaChart,
  Bar,
  BarChart,
  CartesianGrid,
  Cell,
  ResponsiveContainer,
  Tooltip,
  XAxis,
  YAxis,
} from "recharts";

import {
  ALL_VERSIONS,
  RANGES,
  type RangeId,
  setView,
  useViewState,
} from "@/components/use-view-state";
import { useTheme } from "@/components/use-theme";
import { chartTheme, colourByVersion, compareVersions } from "@/lib/chart-palette";
import { TELEMETRY_URL } from "@/lib/site";
import { type PublicStats, parsePublicStats } from "@/lib/stats";

// Keys inside a row of the daily series. Launches are stored under the
// version's own name so a stacked chart can address them directly; new
// installs get a prefix because a version called "newInstalls" is not
// impossible, and silently adding two numbers together is the kind of
// bug nobody finds by looking.
const newInstallsKey = (version: string) => `ni:${version}`;
const CUMULATIVE = "cumulative";

type Load =
  | { state: "loading" }
  | { state: "ready"; stats: PublicStats }
  | { state: "failed"; reason: string };

type Row = Record<string, number | string>;

function addDays(day: string, delta: number): string {
  const date = new Date(`${day}T00:00:00Z`);
  date.setUTCDate(date.getUTCDate() + delta);
  return date.toISOString().slice(0, 10);
}

/**
 * Every calendar day from the first report to the last, with the days
 * nobody reported on filled in as zeroes, and a running install total
 * on each.
 *
 * The running total is computed over the WHOLE history before any
 * window is applied: a 30-day view of a two-year-old project must start
 * the curve where the project actually is, not at zero. It is exact
 * rather than an estimate - the server increments new_installs only
 * when it creates an install row, so these sum to total_installs.
 */
function buildHistory(stats: PublicStats, versions: string[]): Row[] {
  const days = stats.daily.map((row) => row.day).sort();
  if (days.length === 0) return [];

  const rows = new Map<string, Row>();
  for (let day = days[0]; day <= days[days.length - 1]; day = addDays(day, 1)) {
    const row: Row = { day, newInstalls: 0 };
    for (const version of versions) {
      row[version] = 0;
      row[newInstallsKey(version)] = 0;
    }
    rows.set(day, row);
  }

  for (const row of stats.daily) {
    const target = rows.get(row.day);
    if (!target) continue;
    target[row.version] = (target[row.version] as number) + row.reporting_days;
    target[newInstallsKey(row.version)] =
      (target[newInstallsKey(row.version)] as number) + row.new_installs;
    target.newInstalls = (target.newInstalls as number) + row.new_installs;
  }

  const ordered = [...rows.values()];
  const running = new Map<string, number>([[CUMULATIVE, 0]]);
  for (const row of ordered) {
    running.set(CUMULATIVE, (running.get(CUMULATIVE) ?? 0) + (row.newInstalls as number));
    row[CUMULATIVE] = running.get(CUMULATIVE) ?? 0;
    for (const version of versions) {
      const key = `c:${version}`;
      running.set(key, (running.get(key) ?? 0) + (row[newInstallsKey(version)] as number));
      row[key] = running.get(key) ?? 0;
    }
  }
  return ordered;
}

function Tile({ label, value, note }: { label: string; value: number; note?: string }) {
  return (
    <div>
      <p className="text-xs text-ink-3">{label}</p>
      <p className="mt-1 text-2xl font-semibold">{value.toLocaleString("en-GB")}</p>
      {note ? <p className="text-xs text-ink-3">{note}</p> : null}
    </div>
  );
}

function ChartTooltip({
  active,
  payload,
  label,
}: {
  active?: boolean;
  payload?: { name?: string; value?: number; color?: string }[];
  label?: string;
}) {
  if (!active || !payload?.length) return null;
  const rows = payload.filter((entry) => (entry.value ?? 0) > 0);
  if (rows.length === 0) return null;
  return (
    <div className="rounded-lg border border-line bg-surface px-3 py-2 text-xs shadow-xl">
      <p className="mb-1 text-ink-3">{label}</p>
      {rows.map((entry) => (
        <p key={entry.name} className="flex items-center gap-2">
          <span
            aria-hidden
            className="inline-block h-2 w-2 rounded-full"
            style={{ backgroundColor: entry.color }}
          />
          <span className="font-medium">
            {(entry.value ?? 0).toLocaleString("en-GB")}
          </span>
          <span className="text-ink-3">
            {(entry.name ?? "").replace(/^(ni|c):/, "")}
          </span>
        </p>
      ))}
    </div>
  );
}

export function StatsDashboard() {
  const [load, setLoad] = useState<Load>({ state: "loading" });
  const theme = chartTheme(useTheme());
  // The view is the URL, not state - see use-view-state.ts.
  const { version: selected, range } = useViewState();

  useEffect(() => {
    let cancelled = false;
    fetch(TELEMETRY_URL, { headers: { Accept: "application/json" } })
      .then(async (response) => {
        if (!response.ok) throw new Error(`the counter answered ${response.status}`);
        return parsePublicStats(await response.json());
      })
      .then((stats) => {
        if (!cancelled) setLoad({ state: "ready", stats });
      })
      .catch((error: unknown) => {
        if (cancelled) return;
        setLoad({
          state: "failed",
          reason: error instanceof Error ? error.message : "unknown error",
        });
      });
    return () => {
      cancelled = true;
    };
  }, []);

  const model = useMemo(() => {
    if (load.state !== "ready") return null;
    const stats = load.stats;
    const versions = [
      ...new Set([
        ...stats.installs_by_current_version.map((row) => row.version),
        ...stats.daily.map((row) => row.version),
      ]),
    ].sort(compareVersions);
    return { stats, versions, history: buildHistory(stats, versions) };
  }, [load]);

  if (load.state === "loading") {
    return <p className="text-ink-3">Reading the counter…</p>;
  }

  if (load.state === "failed") {
    return (
      <div className="rounded-xl border border-line bg-surface p-6">
        <p className="font-medium">The counter did not answer.</p>
        <p className="mt-2 text-sm text-ink-2">{load.reason}</p>
        <p className="mt-2 text-sm text-ink-3">
          Nothing is wrong with the application — this page and the counter
          are separate services, and only this page is affected.
        </p>
      </div>
    );
  }

  const { stats, versions, history } = model!;
  const colours = colourByVersion(versions, theme);

  const days = RANGES.find((entry) => entry.id === range)?.days ?? null;
  const rows = days === null ? history : history.slice(-days);
  const windowStart = rows.at(0)?.day as string | undefined;

  const inWindow = versions.filter((version) =>
    rows.some((row) => (row[version] as number) > 0),
  );
  const showing = selected === ALL_VERSIONS ? inWindow : [selected];
  const newInstallsOf =
    selected === ALL_VERSIONS ? "newInstalls" : newInstallsKey(selected);
  const cumulativeOf = selected === ALL_VERSIONS ? CUMULATIVE : `c:${selected}`;

  // Scoped figures, added up from the same rows the charts draw, so the
  // numbers and the pictures cannot disagree.
  const reportsInRange = rows.reduce(
    (total, row) =>
      total + showing.reduce((sum, v) => sum + (row[v] as number), 0),
    0,
  );
  const installsInRange = rows.reduce(
    (total, row) => total + (row[newInstallsOf] as number),
    0,
  );

  const tableRows = (
    selected === ALL_VERSIONS
      ? stats.daily
      : stats.daily.filter((row) => row.version === selected)
  ).filter((row) => !windowStart || row.day >= windowStart);

  const axisTick = { fill: theme.axis, fontSize: 12 } as const;
  const dayAxis = (
    <XAxis
      dataKey="day"
      tick={axisTick}
      tickLine={false}
      axisLine={{ stroke: theme.grid }}
      minTickGap={28}
      tickFormatter={(day: string) => day.slice(5)}
    />
  );
  const rangeLabel =
    RANGES.find((entry) => entry.id === range)?.label.toLowerCase() ?? "";
  const scope = range === "all" ? "all time" : `last ${rangeLabel}`;

  return (
    <div className="space-y-10">
      {/* As of today. Nothing here answers to the controls below: these
          are the figures the server computes over the whole history,
          and a window cannot be applied to them after the fact.
          Deliberately NOT here: a total report count. It appears once,
          below the controls, where it carries the window it belongs to
          - two tiles reading "Reports, all time" with different numbers
          is how a dashboard loses a reader's trust. */}
      <section className="flex flex-wrap items-end gap-x-14 gap-y-6 rounded-2xl border border-line bg-surface p-6">
        <div>
          <p className="text-xs text-ink-3">Installs, all time</p>
          <p className="mt-1 text-5xl font-semibold tracking-tight">
            {stats.total_installs.toLocaleString("en-GB")}
          </p>
        </div>
        <Tile
          label="Active installs"
          value={stats.active_installs_30d}
          note="reported in the last 30 days"
        />
        <Tile label="Versions seen" value={stats.installs_by_current_version.length} />
      </section>

      <section>
        <h2 className="font-semibold">Installs by version</h2>
        <p className="mt-1 text-sm text-ink-2">
          Each install counts once, under the version it reported most
          recently — so this is where everyone is now, not a history.
          {selected !== ALL_VERSIONS ? " The chosen version is highlighted." : ""}
        </p>
        <div
          className="mt-4"
          style={{ height: `${Math.max(stats.installs_by_current_version.length, 1) * 36 + 24}px` }}
        >
          <ResponsiveContainer width="100%" height="100%">
            <BarChart
              layout="vertical"
              data={stats.installs_by_current_version}
              margin={{ top: 0, right: 56, bottom: 0, left: 0 }}
            >
              <XAxis type="number" hide />
              <YAxis
                type="category"
                dataKey="version"
                tick={axisTick}
                tickLine={false}
                axisLine={false}
                width={72}
              />
              <Tooltip content={<ChartTooltip />} cursor={{ fill: theme.cursor }} />
              <Bar
                dataKey="installs"
                name="installs"
                radius={[0, 4, 4, 0]}
                maxBarSize={20}
                isAnimationActive={false}
              >
                {stats.installs_by_current_version.map((row) => (
                  <Cell
                    key={row.version}
                    // Emphasis rather than filtering: the chart whose
                    // job is comparing versions would be a single bar
                    // with nothing to compare it to.
                    fill={
                      selected === ALL_VERSIONS || selected === row.version
                        ? colours.get(row.version)
                        : theme.muted
                    }
                  />
                ))}
              </Bar>
            </BarChart>
          </ResponsiveContainer>
        </div>
      </section>

      {/* One control row, above everything it scopes - never inside a
          chart, and never one per chart, so the figures below always
          agree with each other. */}
      <div className="flex flex-wrap items-center gap-x-6 gap-y-3 border-t border-line pt-8">
        <div className="flex items-center gap-2">
          <span className="text-sm text-ink-3">Period</span>
          <div className="flex rounded-lg border border-line p-0.5">
            {RANGES.map((entry) => (
              <button
                key={entry.id}
                type="button"
                onClick={() => setView({ range: entry.id as RangeId })}
                aria-pressed={range === entry.id}
                className={`rounded-md px-3 py-1 text-sm transition-colors ${
                  range === entry.id
                    ? "bg-accent text-on-accent"
                    : "text-ink-2 hover:bg-surface-2 hover:text-ink"
                }`}
              >
                {entry.label}
              </button>
            ))}
          </div>
        </div>

        <div className="flex items-center gap-2">
          <label htmlFor="version" className="text-sm text-ink-3">
            Version
          </label>
          <select
            id="version"
            value={selected}
            onChange={(event) => setView({ version: event.target.value })}
            className="rounded-lg border border-line bg-surface px-3 py-1.5 text-sm text-ink transition-colors hover:border-brand-soft"
          >
            <option value={ALL_VERSIONS}>All versions</option>
            {[...versions].reverse().map((version) => (
              <option key={version} value={version}>
                {version}
              </option>
            ))}
          </select>
        </div>
      </div>

      <section className="flex flex-wrap gap-x-14 gap-y-6">
        <Tile
          label={`Reports, ${scope}`}
          value={reportsInRange}
          note={windowStart ? `since ${windowStart}` : undefined}
        />
        <Tile label={`New installs, ${scope}`} value={installsInRange} />
      </section>

      <section>
        <h2 className="font-semibold">Installs over time</h2>
        <p className="mt-1 text-sm text-ink-2">
          {selected === ALL_VERSIONS
            ? "Every install that has ever reported, added up. It only ever rises: an install that stops reporting is never removed."
            : `Installs whose first report was ${selected}, added up.`}
        </p>
        <div className="mt-4 h-56">
          <ResponsiveContainer width="100%" height="100%">
            <AreaChart data={rows} margin={{ top: 4, right: 8, bottom: 0, left: 0 }}>
              <CartesianGrid stroke={theme.grid} vertical={false} />
              {dayAxis}
              <YAxis tick={axisTick} tickLine={false} axisLine={false} width={44} />
              <Tooltip content={<ChartTooltip />} cursor={{ stroke: theme.axis }} />
              <Area
                type="monotone"
                dataKey={cumulativeOf}
                name="installs"
                stroke={
                  selected === ALL_VERSIONS
                    ? theme.series[0]
                    : colours.get(selected)
                }
                strokeWidth={2}
                fill={
                  selected === ALL_VERSIONS
                    ? theme.series[0]
                    : colours.get(selected)
                }
                fillOpacity={0.12}
                isAnimationActive={false}
              />
            </AreaChart>
          </ResponsiveContainer>
        </div>
      </section>

      <section>
        <h2 className="font-semibold">Reports per day</h2>
        <p className="mt-1 text-sm text-ink-2">
          One report per install per calendar day, so a column is how many
          installs were used that day — stacked by the version each one
          reported.
        </p>
        {showing.length > 1 ? (
          <ul className="mt-4 flex flex-wrap gap-x-4 gap-y-2 text-xs text-ink-2">
            {[...showing].reverse().map((version) => (
              <li key={version} className="flex items-center gap-1.5">
                <span
                  aria-hidden
                  className="inline-block h-2.5 w-2.5 rounded-sm"
                  style={{ backgroundColor: colours.get(version) }}
                />
                {version}
              </li>
            ))}
          </ul>
        ) : null}
        <div className="mt-4 h-72">
          <ResponsiveContainer width="100%" height="100%">
            <BarChart data={rows} margin={{ top: 4, right: 8, bottom: 0, left: 0 }}>
              <CartesianGrid stroke={theme.grid} vertical={false} />
              {dayAxis}
              <YAxis tick={axisTick} tickLine={false} axisLine={false} width={44} />
              <Tooltip content={<ChartTooltip />} cursor={{ fill: theme.cursor }} />
              {showing.map((version) => (
                <Bar
                  key={version}
                  dataKey={version}
                  stackId="reports"
                  fill={colours.get(version)}
                  maxBarSize={22}
                  isAnimationActive={false}
                />
              ))}
            </BarChart>
          </ResponsiveContainer>
        </div>
      </section>

      <section>
        <h2 className="font-semibold">New installs per day</h2>
        <p className="mt-1 text-sm text-ink-2">
          The first day an install reported.
        </p>
        <div className="mt-4 h-56">
          <ResponsiveContainer width="100%" height="100%">
            <BarChart data={rows} margin={{ top: 4, right: 8, bottom: 0, left: 0 }}>
              <CartesianGrid stroke={theme.grid} vertical={false} />
              {dayAxis}
              <YAxis
                tick={axisTick}
                tickLine={false}
                axisLine={false}
                width={44}
                allowDecimals={false}
              />
              <Tooltip content={<ChartTooltip />} cursor={{ fill: theme.cursor }} />
              <Bar
                dataKey={newInstallsOf}
                name="new installs"
                fill={
                  selected === ALL_VERSIONS
                    ? theme.series[0]
                    : colours.get(selected)
                }
                maxBarSize={22}
                radius={[3, 3, 0, 0]}
                isAnimationActive={false}
              />
            </BarChart>
          </ResponsiveContainer>
        </div>
      </section>

      <details className="rounded-xl border border-line bg-surface p-5">
        <summary className="cursor-pointer text-sm text-ink-2">
          Show every figure as a table ({tableRows.length} rows)
        </summary>
        <div className="mt-4 max-h-96 overflow-auto">
          <table className="w-full text-sm">
            <thead className="sticky top-0 bg-surface text-left text-ink-3">
              <tr>
                <th className="py-2 pr-4 font-medium">Day</th>
                <th className="py-2 pr-4 font-medium">Version</th>
                <th className="py-2 pr-4 text-right font-medium">Reports</th>
                <th className="py-2 text-right font-medium">New installs</th>
              </tr>
            </thead>
            <tbody className="tabular-nums">
              {tableRows.map((row) => (
                <tr key={`${row.day}-${row.version}`} className="border-t border-line/60">
                  <td className="py-1.5 pr-4">{row.day}</td>
                  <td className="py-1.5 pr-4">{row.version}</td>
                  <td className="py-1.5 pr-4 text-right">{row.reporting_days}</td>
                  <td className="py-1.5 text-right">{row.new_installs}</td>
                </tr>
              ))}
            </tbody>
          </table>
        </div>
      </details>
    </div>
  );
}
