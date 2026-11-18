import type { Metadata } from "next";
import Markdown from "react-markdown";
import remarkGfm from "remark-gfm";

import { getReleases } from "@/lib/releases";
import { REPO_URL } from "@/lib/site";

export const metadata: Metadata = {
  title: "Release notes",
  description: "What changed in each release of familiar.",
};

function changelog(notes: string): string {
  const body = notes.replace(/[ \t]*\(#[0-9]+\)/g, "").trim();
  if (!/^Changes:[ \t]*\r?\n/i.test(body)) return body;

  // Older releases use "Changes:" followed by two-space-indented
  // bullets. Give the page its own heading and make those bullets a
  // flat list; leave any future Markdown format untouched.
  return body
    .replace(/^Changes:[ \t]*\r?\n/i, "")
    .replace(/^ {2}(?=- )/gm, "")
    .trim();
}

export default async function ReleasesPage() {
  const releases = await getReleases();

  return (
    <div className="mx-auto max-w-4xl px-4 py-16 sm:px-6">
      <p className="text-sm font-medium tracking-wider text-accent uppercase">Project history</p>
      <h1 className="mt-3 text-4xl font-semibold tracking-tight">Releases</h1>
      <p className="mt-5 max-w-2xl text-lg text-ink-2">What changed in each published version of familiar. Download files are on GitHub.</p>
      <div className="mt-10 space-y-3">
        {releases.map((release) => {
          const notes = changelog(release.notes);
          return (
            <article key={release.tag} className="rounded-xl border border-line bg-surface p-5 sm:p-6">
              <div className="flex flex-wrap items-center justify-between gap-3">
                <div className="flex items-center gap-3">
                  <h2 className="text-xl font-semibold">{release.name || release.tag}</h2>
                  {release.prerelease ? <span className="rounded-full border border-line px-2 py-0.5 text-xs text-ink-2">Pre-release</span> : null}
                </div>
                <time dateTime={release.published} className="text-sm text-ink-3">{new Intl.DateTimeFormat("en", { year: "numeric", month: "short", day: "numeric", timeZone: "UTC" }).format(new Date(release.published))}</time>
              </div>
              <p className="mt-2 text-sm text-ink-3">
                {release.name !== release.tag ? `${release.tag} · ` : null}
                {release.assets.length} downloadable formats
              </p>
              <section aria-label={`Changelog for ${release.tag}`} className="mt-5 border-t border-line pt-5">
                <h3 className="font-semibold">What changed</h3>
                {notes ? (
                  <div className="release-notes mt-3 text-sm">
                    <Markdown remarkPlugins={[remarkGfm]} skipHtml>{notes}</Markdown>
                  </div>
                ) : (
                  <p className="mt-3 text-sm text-ink-3">No changelog was published for this version.</p>
                )}
              </section>
              <a href={release.url} className="mt-5 inline-block text-sm font-medium text-accent hover:text-accent-2">View release and download files →</a>
            </article>
          );
        })}
      </div>
      {releases.length === 0 ? <p className="mt-8 text-ink-2">No published releases yet.</p> : null}
      <a href={`${REPO_URL}/releases`} className="mt-8 inline-block text-sm text-accent hover:text-accent-2">View all releases on GitHub →</a>
    </div>
  );
}
