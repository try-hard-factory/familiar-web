// The shape of GET /v1/public, mirrored from the server's own
// stats_payload() in backend/src/handlers.cpp.
//
// `schema` is checked rather than trusted: the endpoint is versioned
// precisely so a consumer can tell a renamed field from one it does not
// know about yet, and a dashboard that silently renders zeroes because
// a field moved is worse than one that says it cannot read the answer.

export const SUPPORTED_SCHEMA = 2;

export type VersionRow = {
  version: string;
  installs: number;
};

export type DailyRow = {
  day: string; // YYYY-MM-DD, UTC
  version: string;
  // Days on which an install reported, not times the application was
  // opened: a client reports at most once a calendar day however often
  // it is started.
  reporting_days: number;
  new_installs: number;
};

export type PublicStats = {
  schema: number;
  generated: string; // YYYY-MM-DD, UTC
  total_installs: number;
  total_reports: number;
  active_installs_30d: number;
  // A snapshot of where every install is now. Entries sum to
  // total_installs, an install moves between them when it updates, and
  // a version nobody runs any more is absent rather than zero.
  installs_by_current_version: VersionRow[];
  // The ledger: one entry per (day, version), never rewritten once its
  // day is over.
  daily: DailyRow[];
};

function isRecord(value: unknown): value is Record<string, unknown> {
  return typeof value === "object" && value !== null;
}

function isNumber(value: unknown): value is number {
  return typeof value === "number" && Number.isFinite(value);
}

/**
 * Narrows an unknown response body to PublicStats, or throws with a
 * reason the page can show. This is a network boundary: the body is
 * whatever the server (or a proxy, or a captive portal) actually sent.
 */
export function parsePublicStats(body: unknown): PublicStats {
  if (!isRecord(body)) {
    throw new Error("the counter returned something that is not an object");
  }
  if (body.schema !== SUPPORTED_SCHEMA) {
    throw new Error(
      `the counter speaks schema ${String(body.schema)}, this page reads ${SUPPORTED_SCHEMA}`,
    );
  }

  const numbers = [
    "total_installs",
    "total_reports",
    "active_installs_30d",
  ] as const;
  for (const key of numbers) {
    if (!isNumber(body[key])) {
      throw new Error(`the counter left out ${key}`);
    }
  }

  if (
    !Array.isArray(body.installs_by_current_version) ||
    !Array.isArray(body.daily)
  ) {
    throw new Error(
      "the counter left out installs_by_current_version or daily",
    );
  }

  const byVersion: VersionRow[] = body.installs_by_current_version.map((row) => {
    if (!isRecord(row) || typeof row.version !== "string" || !isNumber(row.installs)) {
      throw new Error(
        "an installs_by_current_version row is not {version, installs}",
      );
    }
    return { version: row.version, installs: row.installs };
  });

  const daily: DailyRow[] = body.daily.map((row) => {
    if (
      !isRecord(row) ||
      typeof row.day !== "string" ||
      typeof row.version !== "string" ||
      !isNumber(row.reporting_days) ||
      !isNumber(row.new_installs)
    ) {
      throw new Error(
        "a daily row is not {day, version, reporting_days, new_installs}",
      );
    }
    return {
      day: row.day,
      version: row.version,
      reporting_days: row.reporting_days,
      new_installs: row.new_installs,
    };
  });

  return {
    schema: body.schema,
    generated: typeof body.generated === "string" ? body.generated : "",
    total_installs: body.total_installs as number,
    total_reports: body.total_reports as number,
    active_installs_30d: body.active_installs_30d as number,
    installs_by_current_version: byVersion,
    daily,
  };
}
