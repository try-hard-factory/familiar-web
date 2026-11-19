import type { Metadata } from "next";

import { StatsDashboard } from "@/components/stats-dashboard";

export const metadata: Metadata = {
  title: "Install counter",
  description:
    "How many installs of Familiar there are and how many report in each day, published as a lower bound.",
};

export default function StatsPage() {
  return (
    <div className="mx-auto max-w-5xl px-4 py-16 sm:px-6">
      <h1 className="text-4xl font-semibold tracking-tight">
        Install counter
      </h1>
      <p className="mt-4 max-w-2xl text-ink-2">
        The numbers the application reports, published as they are. They
        are read live from the counter when this page loads, so they are
        never older than a few minutes.
      </p>

      <div className="mt-12">
        <StatsDashboard />
      </div>

      <section className="mt-16 rounded-2xl border border-line bg-surface p-6">
        <h2 className="font-semibold">How to read this</h2>
        <p className="mt-2 text-sm text-ink-2">
          These are a lower bound, not a measurement.
        </p>
        <ul className="mt-3 space-y-2 text-sm text-ink-2">
          <li>
            Reporting is opt-in: the application asks once, on first run,
            and sends nothing unless the answer is yes.
          </li>
          <li>
            An install reports at most once per calendar day, so
            &ldquo;reports&rdquo; counts days an install was used, not
            launches.
          </li>
          <li>
            The endpoint is open. The limits in front of it make inflating
            a count inconvenient, not impossible.
          </li>
          <li>
            Nothing finer than a calendar day is stored, and no addresses
            at all — so these charts are everything the database can
            answer. There is no retention curve or geography behind them,
            not even privately.
          </li>
        </ul>
      </section>
    </div>
  );
}
