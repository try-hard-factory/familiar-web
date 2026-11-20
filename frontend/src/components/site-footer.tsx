import Link from "next/link";

import { DiscordIcon, XIcon } from "@/components/social-icons";
import { BOOSTY_URL, ISSUES_URL, LAVA_URL, LICENSE, REPO_URL, SITE_NAME } from "@/lib/site";

function HeartIcon() {
  return (
    <svg aria-hidden="true" viewBox="0 0 24 24" fill="none" className="h-6 w-6" stroke="currentColor" strokeWidth="1.8" strokeLinecap="round" strokeLinejoin="round">
      <path d="M20.8 8.2c0 4.3-5.2 8.4-8.8 11-3.6-2.6-8.8-6.7-8.8-11a4.8 4.8 0 0 1 8.8-2.6 4.8 4.8 0 0 1 8.8 2.6Z" />
    </svg>
  );
}

function SparkIcon() {
  return (
    <svg aria-hidden="true" viewBox="0 0 24 24" fill="none" className="h-6 w-6" stroke="currentColor" strokeWidth="1.8" strokeLinecap="round" strokeLinejoin="round">
      <path d="m12 2 1.8 6.2L20 10l-6.2 1.8L12 18l-1.8-6.2L4 10l6.2-1.8L12 2Z" />
      <path d="m19 17 .6 1.4L21 19l-1.4.6L19 21l-.6-1.4L17 19l1.4-.6L19 17Z" />
    </svg>
  );
}

function ExternalArrowIcon() {
  return (
    <svg aria-hidden="true" viewBox="0 0 20 20" fill="none" className="h-5 w-5 shrink-0" stroke="currentColor" strokeWidth="1.7" strokeLinecap="round" strokeLinejoin="round">
      <path d="M5 15 15 5M7 5h8v8" />
    </svg>
  );
}

export function SiteFooter() {
  return (
    <footer className="mt-16 border-t border-line">
      <section aria-labelledby="community-title" className="mx-auto max-w-6xl px-4 pt-10 sm:px-6">
        <div className="flex flex-col gap-6 rounded-2xl border border-line bg-surface p-6 sm:p-8 lg:flex-row lg:items-center lg:justify-between">
          <div>
            <p className="text-xs font-semibold tracking-wider text-accent uppercase">Community</p>
            <h2 id="community-title" className="mt-2 text-xl font-semibold">Follow Familiar</h2>
            <p className="mt-2 text-sm text-ink-2">Release updates on X, feedback and discussion on Discord.</p>
          </div>
          <div className="flex flex-wrap gap-3">
            <a href="https://x.com/familiar_app" target="_blank" rel="noopener noreferrer" className="inline-flex items-center gap-2 rounded-lg border border-line bg-page px-5 py-3 font-medium text-ink transition-colors hover:border-accent hover:bg-surface-2"><XIcon />Follow on X</a>
            <a href="https://discord.gg/3672sNT5qA" target="_blank" rel="noopener noreferrer" className="inline-flex items-center gap-2 rounded-lg bg-accent px-5 py-3 font-medium text-on-accent transition-colors hover:bg-accent-2"><DiscordIcon />Join Discord</a>
          </div>
        </div>
      </section>

      <section aria-labelledby="support-title" className="mx-auto max-w-6xl px-4 pt-6 sm:px-6">
        <div className="flex flex-col gap-7 rounded-2xl border border-line bg-surface p-6 sm:p-8 lg:flex-row lg:items-center lg:justify-between">
          <div>
            <p className="text-sm font-medium tracking-wider text-accent uppercase">Open source</p>
            <h2 id="support-title" className="mt-2 text-2xl font-semibold tracking-tight">Support Familiar</h2>
            <p className="mt-3 max-w-xl text-ink-2">If Familiar helps your work, you can support its development.</p>
          </div>
          <div className="grid gap-3 sm:grid-cols-2 lg:w-[430px] lg:shrink-0">
            <a href={LAVA_URL} target="_blank" rel="noopener noreferrer" className="group flex min-h-20 items-center gap-3 rounded-xl border border-line bg-page p-3.5 shadow-sm transition-all duration-200 hover:border-accent/60 hover:bg-surface-2 hover:shadow-lg motion-safe:hover:-translate-y-0.5 focus-visible:outline-2 focus-visible:outline-offset-2 focus-visible:outline-accent">
              <span className="flex h-11 w-11 shrink-0 items-center justify-center rounded-lg bg-accent-deep text-accent"><HeartIcon /></span>
              <span className="min-w-0 flex-1">
                <span className="block text-xs text-ink-3">Support on</span>
                <span className="block text-base font-semibold text-ink">Lava.top</span>
              </span>
              <span className="text-ink-3 transition-colors group-hover:text-accent"><ExternalArrowIcon /></span>
            </a>
            <a href={BOOSTY_URL} target="_blank" rel="noopener noreferrer" className="group flex min-h-20 items-center gap-3 rounded-xl border border-line bg-page p-3.5 shadow-sm transition-all duration-200 hover:border-accent/60 hover:bg-surface-2 hover:shadow-lg motion-safe:hover:-translate-y-0.5 focus-visible:outline-2 focus-visible:outline-offset-2 focus-visible:outline-accent">
              <span className="flex h-11 w-11 shrink-0 items-center justify-center rounded-lg bg-accent-deep text-accent"><SparkIcon /></span>
              <span className="min-w-0 flex-1">
                <span className="block text-xs text-ink-3">Support on</span>
                <span className="block text-base font-semibold text-ink">Boosty</span>
              </span>
              <span className="text-ink-3 transition-colors group-hover:text-accent"><ExternalArrowIcon /></span>
            </a>
          </div>
        </div>
      </section>

      <div className="mx-auto grid max-w-6xl gap-8 px-4 py-12 sm:grid-cols-2 sm:px-6 lg:grid-cols-4">
        <div>
          <p className="font-semibold">{SITE_NAME}</p>
          <p className="mt-2 text-sm text-ink-3">
            An open source reference board for 2D/3D artists.
          </p>
        </div>

        <nav className="text-sm">
          <p className="mb-3 font-medium text-ink-2">Get it</p>
          <ul className="space-y-2 text-ink-3">
            <li>
              <Link className="hover:text-ink" href="/download/">
                Download
              </Link>
            </li>
            <li>
              <Link className="hover:text-ink" href="/releases/">
                Release notes
              </Link>
            </li>
          </ul>
        </nav>

        <nav className="text-sm">
          <p className="mb-3 font-medium text-ink-2">Learn</p>
          <ul className="space-y-2 text-ink-3">
            <li>
              <Link className="hover:text-ink" href="/docs/">
                Documentation
              </Link>
            </li>
            <li>
              <Link className="hover:text-ink" href="/stats/">
                Install counter
              </Link>
            </li>
            <li>
              <Link className="hover:text-ink" href="/roadmap/">
                Roadmap
              </Link>
            </li>
          </ul>
        </nav>

        <nav className="text-sm">
          <p className="mb-3 font-medium text-ink-2">Project</p>
          <ul className="space-y-2 text-ink-3">
            <li>
              <a className="hover:text-ink" href={REPO_URL}>
                Source
              </a>
            </li>
            <li>
              <a className="hover:text-ink" href={ISSUES_URL}>
                Issues
              </a>
            </li>
            <li>
              <Link className="hover:text-ink" href="/privacy/">
                Privacy
              </Link>
            </li>
          </ul>
        </nav>
      </div>

      <div className="mx-auto max-w-6xl px-4 pb-12 text-sm text-ink-3 sm:px-6">
        © {new Date().getUTCFullYear()} try-hard-factory · {LICENSE}
      </div>
    </footer>
  );
}
