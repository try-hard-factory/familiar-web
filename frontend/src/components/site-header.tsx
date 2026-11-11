import Image from "next/image";
import Link from "next/link";

import { ThemeToggle } from "@/components/theme-toggle";
import { REPO_URL, SITE_NAME } from "@/lib/site";

const NAV = [
  { href: "/download/", label: "Download" },
  { href: "/docs/", label: "Docs" },
  { href: "/releases/", label: "Releases" },
  { href: "/blog/", label: "Blog" },
  { href: "/stats/", label: "Stats" },
];

export function SiteHeader() {
  return (
    <header className="sticky top-0 z-50 border-b border-line bg-page/80 backdrop-blur">
      <div className="mx-auto flex max-w-6xl flex-wrap items-center gap-x-6 gap-y-3 px-4 py-3 sm:px-6">
        <Link
          href="/"
          className="flex items-center gap-2.5 font-semibold tracking-tight"
        >
          <Image
            src="/icon.png"
            alt=""
            width={28}
            height={28}
            className="rounded-[7px]"
            priority
          />
          <span className="text-[17px]">{SITE_NAME}</span>
        </Link>

        <nav className="flex flex-1 flex-wrap items-center gap-x-5 gap-y-2 text-sm text-ink-2">
          {NAV.map((item) => (
            <Link
              key={item.href}
              href={item.href}
              className="transition-colors hover:text-ink"
            >
              {item.label}
            </Link>
          ))}
        </nav>

        <div className="flex items-center gap-4">
          <a
            href={REPO_URL}
            className="text-sm text-ink-2 transition-colors hover:text-ink"
          >
            GitHub
          </a>
          <ThemeToggle />
        </div>
      </div>
    </header>
  );
}
