import Link from "next/link";

import { DiscordIcon, XIcon } from "@/components/social-icons";
import { BOOSTY_URL, ISSUES_URL, LAVA_URL, LICENSE, REPO_URL, SITE_NAME } from "@/lib/site";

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
            <li>
              <a className="hover:text-ink" href={LAVA_URL} target="_blank" rel="noopener noreferrer">
                Support on Lava.top
              </a>
            </li>
            <li>
              <a className="hover:text-ink" href={BOOSTY_URL} target="_blank" rel="noopener noreferrer">
                Support on Boosty
              </a>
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
