import type { Metadata } from "next";
import Link from "next/link";
import { notFound } from "next/navigation";

import { DocsShell } from "@/components/docs-shell";
import { chapterHref, getChapter, handbook } from "@/lib/handbook";

export function generateStaticParams() {
  return handbook.map(({ slug }) => ({ slug }));
}

export async function generateMetadata({ params }: PageProps<"/docs/[slug]">): Promise<Metadata> {
  const { slug } = await params;
  const chapter = getChapter(slug);
  return chapter ? { title: `${chapter.title} | Handbook`, description: chapter.summary } : {};
}

export default async function ChapterPage({ params }: PageProps<"/docs/[slug]">) {
  const { slug } = await params;
  const chapter = getChapter(slug);
  if (!chapter) notFound();

  const index = handbook.findIndex((item) => item.slug === slug);
  const previous = index > 0 ? handbook[index - 1] : null;
  const next = handbook[index + 1] ?? null;

  return (
    <DocsShell activeSlug={slug}>
      <div className="grid gap-12 xl:grid-cols-[minmax(0,1fr)_12rem]">
        <article className="min-w-0 max-w-3xl">
          <Link href="/docs/" className="text-sm font-medium text-accent hover:text-accent-2">← Handbook</Link>
          <p className="mt-8 text-xs font-semibold tracking-[0.16em] text-ink-3 uppercase">Chapter {String(index + 1).padStart(2, "0")}</p>
          <h1 className="mt-2 text-4xl font-semibold tracking-tight sm:text-5xl">{chapter.title}</h1>
          <p className="mt-5 text-lg leading-relaxed text-ink-2">{chapter.summary}</p>

          <div className="mt-12 border-t border-line">
            {chapter.sections.map((section) => (
              <section key={section.id} aria-labelledby={section.id} className="docs-prose border-b border-line py-9">
                <h2 id={section.id} className="scroll-mt-28 text-2xl font-semibold tracking-tight">{section.title}</h2>
                <div className="mt-5">{section.content}</div>
              </section>
            ))}
          </div>

          <nav aria-label="Handbook pages" className="mt-10 grid gap-3 sm:grid-cols-2">
            <Link href={previous ? chapterHref(previous.slug) : "/docs/"} className="rounded-xl border border-line p-4 transition-colors hover:border-accent hover:bg-surface">
              <span className="block text-xs text-ink-3">Previous</span>
              <span className="mt-1 block font-medium">← {previous?.title ?? "Introduction"}</span>
            </Link>
            {next ? <Link href={chapterHref(next.slug)} className="rounded-xl border border-line p-4 text-right transition-colors hover:border-accent hover:bg-surface">
              <span className="block text-xs text-ink-3">Next</span>
              <span className="mt-1 block font-medium">{next.title} →</span>
            </Link> : <Link href="/docs/" className="rounded-xl border border-line p-4 text-right transition-colors hover:border-accent hover:bg-surface">
              <span className="block text-xs text-ink-3">Back to</span>
              <span className="mt-1 block font-medium">Handbook →</span>
            </Link>}
          </nav>
        </article>

        <aside aria-label="On this page" className="hidden xl:block">
          <div className="sticky top-28 border-l border-line pl-4">
            <p className="mb-3 text-xs font-semibold tracking-wider text-ink-3 uppercase">On this page</p>
            <nav className="space-y-2 text-sm text-ink-2">
              {chapter.sections.map((section) => <a key={section.id} className="block hover:text-accent" href={`#${section.id}`}>{section.title}</a>)}
            </nav>
          </div>
        </aside>
      </div>
    </DocsShell>
  );
}
