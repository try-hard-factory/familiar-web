import type { Metadata } from "next";

export const metadata: Metadata = {
  title: "Roadmap",
  description: "The Familiar roadmap is coming soon.",
};

export default function RoadmapPage() {
  return (
    <div className="mx-auto max-w-4xl px-4 py-16 sm:px-6">
      <p className="text-sm font-semibold tracking-[0.16em] text-accent uppercase">Plans for Familiar</p>
      <h1 className="mt-4 text-4xl font-semibold tracking-tight sm:text-5xl">Roadmap</h1>

      <div className="mt-12 rounded-2xl border border-line bg-surface p-8 sm:p-12">
        <span className="inline-flex rounded-full border border-accent/50 bg-accent-deep px-3 py-1 text-xs font-semibold tracking-wide text-accent uppercase">
          Coming soon
        </span>
        <h2 className="mt-6 text-2xl font-semibold tracking-tight">A clearer view of what&apos;s next</h2>
        <p className="mt-3 max-w-2xl leading-relaxed text-ink-2">
          We&apos;re organizing the project&apos;s tasks on GitHub. Once they&apos;re ready, we&apos;ll share the roadmap here.
        </p>
      </div>
    </div>
  );
}
