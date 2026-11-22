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

        <section aria-labelledby="quick-tutorials-title" className="mt-14 border-t border-line pt-10">
          <p className="text-sm font-medium text-accent">QUICK TUTORIALS</p>
          <h2 id="quick-tutorials-title" className="mt-1 text-2xl font-semibold">Learn one feature at a time</h2>

          <article id="always-on-top" className="mt-7">
            <div className="flex flex-wrap items-baseline justify-between gap-2">
              <h3 className="text-xl font-semibold">Keep references on top while you draw</h3>
              <span className="text-sm text-ink-3">1 min 17 sec</span>
            </div>
            <p className="mt-2 text-ink-2">See how Always On Top and Transparent To Mouse keep a reference visible while your clicks reach the drawing app underneath.</p>
            <div className="mt-5 overflow-hidden rounded-2xl border border-line bg-black shadow-[0_24px_80px_rgba(0,0,0,.18)]">
              <video className="aspect-video w-full" controls preload="none" poster="/always-on-top-poster.jpg?v=20261122" aria-label="Short tutorial showing Familiar above a drawing app while mouse input passes through">
                <source src="/always-on-top.mp4?v=20261122" type="video/mp4" />
                <p>Your browser cannot play this video. <a href="/always-on-top.mp4?v=20261122">Download the tutorial</a> instead.</p>
              </video>
            </div>
            <p className="mt-3 text-sm text-ink-3">More details in the <Link href="/docs/navigation/#overlay" className="font-medium text-accent hover:text-accent-2">canvas and window guide</Link>.</p>
          </article>

          <article id="pinned-notes" className="mt-10 border-t border-line pt-10">
            <div className="flex flex-wrap items-baseline justify-between gap-2">
              <h3 className="text-xl font-semibold">Add notes to your references</h3>
              <span className="text-sm text-ink-3">1 min 1 sec</span>
            </div>
            <p className="mt-2 text-ink-2">Create a text note on an image, then move, resize, and rotate the image to see the note follow it.</p>
            <div className="mt-5 overflow-hidden rounded-2xl border border-line bg-black shadow-[0_24px_80px_rgba(0,0,0,.18)]">
              <video className="aspect-video w-full" controls preload="none" poster="/notes-poster.jpg?v=20261122" aria-label="Short tutorial showing how to attach a note to an image in Familiar">
                <source src="/notes.mp4?v=20261122" type="video/mp4" />
                <p>Your browser cannot play this video. <a href="/notes.mp4?v=20261122">Download the tutorial</a> instead.</p>
              </video>
            </div>
            <p className="mt-3 text-sm text-ink-3">More details in the <Link href="/docs/notes-and-groups/#notes" className="font-medium text-accent hover:text-accent-2">notes and groups guide</Link>.</p>
          </article>

          <article id="groups" className="mt-10 border-t border-line pt-10">
            <div className="flex flex-wrap items-baseline justify-between gap-2">
              <h3 className="text-xl font-semibold">Organize images with groups</h3>
              <span className="text-sm text-ink-3">56 sec</span>
            </div>
            <p className="mt-2 text-ink-2">Group reference images, choose a fill color, and put two images into a nested group.</p>
            <div className="mt-5 overflow-hidden rounded-2xl border border-line bg-black shadow-[0_24px_80px_rgba(0,0,0,.18)]">
              <video className="aspect-video w-full" controls preload="none" poster="/groups-poster.jpg?v=20261122" aria-label="Short tutorial showing how to create and color nested image groups in Familiar">
                <source src="/groups.mp4?v=20261122" type="video/mp4" />
                <p>Your browser cannot play this video. <a href="/groups.mp4?v=20261122">Download the tutorial</a> instead.</p>
              </video>
            </div>
            <p className="mt-3 text-sm text-ink-3">More details in the <Link href="/docs/notes-and-groups/#groups" className="font-medium text-accent hover:text-accent-2">notes and groups guide</Link>.</p>
          </article>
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
