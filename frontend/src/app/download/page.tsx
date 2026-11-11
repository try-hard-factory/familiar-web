import type { Metadata } from "next";
import Link from "next/link";

import {
  type Asset,
  type Platform,
  type Release,
  formatSize,
  getLatestRelease,
  getReleases,
} from "@/lib/releases";
import { REPO_URL } from "@/lib/site";

export const metadata: Metadata = {
  title: "Download",
  description:
    "Download familiar for Linux, Windows or macOS. Free and open source, GPL-3.0.",
};

const PLATFORMS: {
  id: Platform;
  name: string;
  requirement: string;
}[] = [
  { id: "windows", name: "Windows", requirement: "Windows 10 or newer, 64-bit" },
  { id: "macos", name: "macOS", requirement: "Apple Silicon (M1 and newer)" },
  { id: "linux", name: "Linux", requirement: "x86-64, glibc-based distributions" },
];

function DownloadButton({ asset, primary }: { asset: Asset; primary: boolean }) {
  const className = primary
    ? "flex items-center justify-between gap-4 rounded-lg bg-accent px-4 py-3 font-medium text-on-accent transition-colors hover:bg-accent-2"
    : "flex items-center justify-between gap-4 rounded-lg border border-line px-4 py-2.5 text-sm transition-colors hover:border-brand-soft hover:bg-surface-2";

  const muted = primary ? "text-on-accent/70" : "text-ink-3";

  return (
    <a href={asset.url} className={className}>
      <span className="flex flex-col">
        <span>{asset.kind}</span>
        {/* Under the name rather than beside it: "Apple Silicon only"
            is as long as the label it qualifies, and on one line it
            wrapped around the file size. */}
        {asset.note ? (
          <span className={`text-xs ${muted}`}>{asset.note}</span>
        ) : null}
      </span>
      <span className={`shrink-0 ${muted}`}>{formatSize(asset.size)}</span>
    </a>
  );
}

function PlatformCard({
  name,
  requirement,
  assets,
}: {
  name: string;
  requirement: string;
  assets: Asset[];
}) {
  // The one marked primary in the classifier, or simply the first the
  // release happens to carry - a platform with assets always offers
  // something rather than rendering an empty card.
  const primary = assets.find((asset) => asset.primary) ?? assets[0];
  const rest = assets.filter((asset) => asset !== primary);

  return (
    <div className="flex flex-col rounded-2xl border border-line bg-surface p-6">
      <h2 className="text-lg font-semibold">{name}</h2>
      <p className="mt-1 text-sm text-ink-3">{requirement}</p>

      {primary ? (
        <div className="mt-5 flex flex-col gap-2">
          <DownloadButton asset={primary} primary />
          {rest.map((asset) => (
            <DownloadButton key={asset.name} asset={asset} primary={false} />
          ))}
        </div>
      ) : (
        <p className="mt-5 text-sm text-ink-3">
          This release carries no build for {name}.
        </p>
      )}
    </div>
  );
}

function published(release: Release) {
  return new Date(release.published).toLocaleDateString("en-GB", {
    day: "numeric",
    month: "long",
    year: "numeric",
    timeZone: "UTC",
  });
}

export default async function DownloadPage() {
  const latest = await getLatestRelease();
  const all = await getReleases();

  if (!latest) {
    // Nothing is published yet. Saying so beats a page of empty cards.
    return (
      <div className="mx-auto max-w-3xl px-4 py-20 sm:px-6">
        <h1 className="text-3xl font-semibold tracking-tight">Download</h1>
        <p className="mt-4 text-ink-2">
          No release has been published yet.{" "}
          <a className="text-accent hover:text-accent-2" href={REPO_URL}>
            Build it from source
          </a>{" "}
          in the meantime.
        </p>
      </div>
    );
  }

  return (
    <div className="mx-auto max-w-6xl px-4 py-16 sm:px-6">
      <h1 className="text-4xl font-semibold tracking-tight">Download</h1>
      <p className="mt-4 text-ink-2">
        Version {latest.tag.replace(/^v/, "")}, released {published(latest)}.{" "}
        <Link className="text-accent hover:text-accent-2" href="/releases/">
          What changed
        </Link>
        .
      </p>

      <div className="mt-10 grid gap-6 lg:grid-cols-3">
        {PLATFORMS.map((platform) => (
          <PlatformCard
            key={platform.id}
            name={platform.name}
            requirement={platform.requirement}
            assets={latest.assets.filter(
              (asset) => asset.platform === platform.id,
            )}
          />
        ))}
      </div>

      <section className="mt-14 grid gap-8 sm:grid-cols-2">
        <div>
          <h2 className="font-medium">Nothing is signed yet</h2>
          <p className="mt-2 text-sm text-ink-2">
            Windows SmartScreen and macOS Gatekeeper will warn about these
            builds, because the project has no code-signing certificate
            yet. The warning is accurate: the files are not signed. Until
            they are, the trustworthy route is to build from source.
          </p>
        </div>
        <div>
          <h2 className="font-medium">Older versions</h2>
          <p className="mt-2 text-sm text-ink-2">
            {all.length} release{all.length === 1 ? "" : "s"} are kept on{" "}
            <a
              className="text-accent hover:text-accent-2"
              href={`${REPO_URL}/releases`}
            >
              the releases page
            </a>
            , with every file each one shipped.
          </p>
        </div>
      </section>
    </div>
  );
}
