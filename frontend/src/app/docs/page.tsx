import type { Metadata } from "next";
import Link from "next/link";

import { DocsShell } from "@/components/docs-shell";
import { chapterHref, handbook } from "@/lib/handbook";
import { ISSUES_URL } from "@/lib/site";

export const metadata: Metadata = {
  title: "Handbook",
  description: "Learn Familiar: the canvas, images, notes, groups, project files, settings, and keyboard shortcuts.",
};

export default function DocsPage() {
  return (
    <DocsShell>
      <div className="max-w-4xl">
        <p className="text-sm font-semibold tracking-[0.16em] text-accent uppercase">Familiar handbook</p>
        <h1 className="mt-4 text-4xl font-semibold tracking-tight sm:text-5xl">Make room for every reference.</h1>
        <p className="mt-5 max-w-2xl text-lg leading-relaxed text-ink-2">Start with a board, then learn the tools that keep your images, notes, and ideas together. The handbook describes features available in Familiar today.</p>

        <section id="tutorial" aria-labelledby="tutorial-title" className="mt-12">
          <div className="mb-5 flex flex-wrap items-end justify-between gap-2">
            <div>
              <p className="text-sm font-medium text-accent">WATCH FIRST</p>
              <h2 id="tutorial-title" className="mt-1 text-2xl font-semibold">A tour of Familiar</h2>
            </div>
            <span className="text-sm text-ink-3">7 min · application walkthrough</span>
          </div>
          <div className="overflow-hidden rounded-2xl border border-line bg-black shadow-[0_24px_80px_rgba(0,0,0,.22)]">
            <video className="aspect-video w-full" controls preload="none" poster="/tutorial-poster.jpg?v=20261121" aria-label="Video tutorial showing Familiar's canvas, images, and settings">
              <source src="/tutorial.mp4?v=20261121" type="video/mp4" />
              <p>Your browser cannot play this video. <a href="/tutorial.mp4?v=20261121">Download the tutorial</a> instead.</p>
            </video>
          </div>
          <p className="mt-3 text-sm text-ink-3">The video shows the desktop application in use. The written chapters below cover the same tools in detail.</p>
        </section>

        <section aria-labelledby="chapters-title" className="mt-16">
          <h2 id="chapters-title" className="text-2xl font-semibold">Explore the handbook</h2>
          <div className="mt-6 grid gap-3 sm:grid-cols-2">
            {handbook.map((chapter, index) => (
              <Link key={chapter.slug} href={chapterHref(chapter.slug)} className="group rounded-xl border border-line bg-surface p-5 transition-colors hover:border-accent hover:bg-surface-2">
                <span className="text-xs font-semibold tracking-wider text-accent">{String(index + 1).padStart(2, "0")} / GUIDE</span>
                <h3 className="mt-2 text-lg font-semibold group-hover:text-accent">{chapter.title}</h3>
                <p className="mt-2 text-sm leading-relaxed text-ink-2">{chapter.summary}</p>
              </Link>
            ))}
          </div>
        </section>

        <div className="mt-12 rounded-xl border border-line bg-surface p-5 text-sm text-ink-2">
          Found something unclear? <a className="font-medium text-accent hover:text-accent-2" href={ISSUES_URL}>Open a GitHub issue</a> or <a className="font-medium text-accent hover:text-accent-2" href="https://discord.gg/3672sNT5qA">ask in Discord</a>. Your feedback helps improve the handbook.
        </div>
      </div>
    </DocsShell>
  );
}
