import Link from "next/link";

import { ISSUES_URL, LICENSE, REPO_URL, SITE_NAME } from "@/lib/site";

export function SiteFooter() {
  return (
    <footer className="mt-24 border-t border-line">
      <div className="mx-auto grid max-w-6xl gap-8 px-4 py-12 sm:grid-cols-2 sm:px-6 lg:grid-cols-4">
        <div>
          <p className="font-semibold">{SITE_NAME}</p>
          <p className="mt-2 text-sm text-ink-3">
            Reference board for 2D/3D artists.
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
              <Link className="hover:text-ink" href="/blog/">
                Blog
              </Link>
            </li>
            <li>
              <Link className="hover:text-ink" href="/stats/">
                Install counter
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
        {LICENSE} · built by try-hard-factory
      </div>
    </footer>
  );
}
