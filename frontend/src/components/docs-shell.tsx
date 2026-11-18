import Link from "next/link";

import { chapterHref, handbook } from "@/lib/handbook";

export function DocsShell({
  activeSlug,
  children,
}: {
  activeSlug?: string;
  children: React.ReactNode;
}) {
  return (
    <div className="mx-auto grid max-w-[88rem] gap-8 px-4 py-10 sm:px-6 lg:grid-cols-[15rem_minmax(0,1fr)] lg:gap-12 lg:py-14 xl:grid-cols-[16rem_minmax(0,1fr)]">
      <aside aria-label="Handbook chapters" className="lg:sticky lg:top-24 lg:self-start">
        <details className="rounded-xl border border-line bg-surface lg:hidden">
          <summary className="cursor-pointer px-4 py-3 font-medium">Handbook chapters</summary>
          <DocsNav activeSlug={activeSlug} />
        </details>
        <div className="hidden lg:block">
          <p className="mb-4 px-3 text-xs font-semibold tracking-[0.16em] text-accent uppercase">Handbook</p>
          <DocsNav activeSlug={activeSlug} />
        </div>
      </aside>
      <div className="min-w-0">{children}</div>
    </div>
  );
}

function DocsNav({ activeSlug }: { activeSlug?: string }) {
  return (
    <nav className="space-y-0.5 p-2 lg:p-0" aria-label="Documentation">
      <Link
        href="/docs/"
        aria-current={activeSlug ? undefined : "page"}
        className={`block rounded-lg px-3 py-2 text-sm transition-colors hover:bg-surface-2 hover:text-ink ${activeSlug ? "text-ink-2" : "bg-accent-deep font-medium text-ink"}`}
      >
        Introduction
      </Link>
      {handbook.map((chapter, index) => (
        <Link
          key={chapter.slug}
          href={chapterHref(chapter.slug)}
          aria-current={activeSlug === chapter.slug ? "page" : undefined}
          className={`flex gap-3 rounded-lg px-3 py-2 text-sm transition-colors hover:bg-surface-2 hover:text-ink ${activeSlug === chapter.slug ? "bg-accent-deep font-medium text-ink" : "text-ink-2"}`}
        >
          <span aria-hidden className="w-4 shrink-0 text-ink-3">{String(index + 1).padStart(2, "0")}</span>
          <span>{chapter.title}</span>
        </Link>
      ))}
    </nav>
  );
}
