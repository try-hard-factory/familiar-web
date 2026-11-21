import { readFile } from "node:fs/promises";

import type { Metadata } from "next";
import Markdown from "react-markdown";
import remarkGfm from "remark-gfm";

import { REPO_URL } from "@/lib/site";

export const metadata: Metadata = {
  title: "Roadmap",
  description: "Product ideas and planned features for Familiar.",
};

async function getRoadmap(): Promise<string> {
  // A local source path lets developers preview edits before pushing the
  // client repository. Published builds read the same file from GitHub.
  if (process.env.FAMILIAR_ROADMAP_FILE) {
    return readFile(process.env.FAMILIAR_ROADMAP_FILE, "utf8");
  }

  const response = await fetch(
    "https://raw.githubusercontent.com/try-hard-factory/familiar/main/ROADMAP.md",
  );
  if (!response.ok) {
    throw new Error(`Could not load Familiar roadmap: ${response.status} ${response.statusText}`);
  }
  return response.text();
}

export default async function RoadmapPage() {
  const roadmap = await getRoadmap();
  const [intro, ...sections] = roadmap.split(/(?=^## )/m);
  const isSuggestion = (section: string) =>
    section.split(/\r?\n/, 1)[0] === "## Suggest a Feature";
  const features = sections.filter((section) => !isSuggestion(section));
  const suggestion = sections.find(isSuggestion);

  return (
    <div className="mx-auto max-w-4xl px-4 py-16 sm:px-6">
      <p className="text-sm font-semibold tracking-[0.16em] text-accent uppercase">Plans for Familiar</p>
      <article className="docs-prose roadmap-intro mt-4">
        <Markdown remarkPlugins={[remarkGfm]} skipHtml>{intro}</Markdown>
      </article>
      <div className="mt-10 space-y-5">
        {features.map((section) => (
          <article key={section.split(/\r?\n/, 1)[0]} className="rounded-2xl border border-line bg-surface p-6 sm:p-8">
            <div className="docs-prose roadmap-card">
              <Markdown remarkPlugins={[remarkGfm]} skipHtml>{section}</Markdown>
            </div>
          </article>
        ))}
      </div>
      {suggestion ? (
        <aside className="mt-12 rounded-2xl border border-accent/40 bg-accent-deep p-6 sm:p-8">
          <div className="docs-prose roadmap-card">
            <Markdown remarkPlugins={[remarkGfm]} skipHtml>{suggestion}</Markdown>
          </div>
        </aside>
      ) : null}
      <p className="mt-10 border-t border-line pt-6 text-sm text-ink-3">
        Read the <a className="font-medium text-accent hover:text-accent-2" href={`${REPO_URL}/blob/main/ROADMAP.md`}>roadmap source on GitHub</a>.
      </p>
    </div>
  );
}
