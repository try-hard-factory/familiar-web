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
    "Download Familiar for Linux and Windows. macOS (Apple Silicon) is coming soon. Free and open source, GPL-3.0.",
};

const PLATFORMS: {
  id: Platform;
  name: string;
  requirement: string;
  comingSoon?: boolean;
}[] = [
  { id: "windows", name: "Windows", requirement: "Windows 10 or newer, 64-bit" },
  { id: "macos", name: "macOS", requirement: "Apple Silicon (M1 and newer)", comingSoon: true },
  { id: "linux", name: "Linux", requirement: "x86-64, glibc-based distributions" },
];

const BETA_FORMATS: Record<Platform, string | null> = {
  windows: "Portable ZIP",
  macos: null,
  linux: "AppImage",
};

function DownloadButton({ asset, primary, disabled }: { asset: Asset; primary: boolean; disabled: boolean }) {
  const className = disabled
    ? "flex w-full cursor-not-allowed items-center justify-between gap-4 rounded-lg border border-line bg-page px-4 py-2.5 text-left text-sm text-ink-3 opacity-60"
    : primary
    ? "flex items-center justify-between gap-4 rounded-lg bg-accent px-4 py-3 font-medium text-on-accent transition-colors hover:bg-accent-2"
    : "flex items-center justify-between gap-4 rounded-lg border border-line px-4 py-2.5 text-sm transition-colors hover:border-brand-soft hover:bg-surface-2";

  const muted = primary && !disabled ? "text-on-accent/70" : "text-ink-3";
  const content = (
    <>
      <span className="flex flex-col">
        <span>{asset.kind}</span>
        {disabled || asset.note ? (
          <span className={`text-xs ${muted}`}>
            {disabled ? "Unavailable during beta" : asset.note}
          </span>
        ) : null}
      </span>
      <span className={`shrink-0 ${muted}`}>{formatSize(asset.size)}</span>
    </>
  );

  if (disabled) {
    return <button type="button" disabled className={className}>{content}</button>;
  }

  return <a href={asset.url} className={className}>{content}</a>;
}

function PlatformCard({
  platform,
  name,
  requirement,
  assets,
  comingSoon = false,
}: {
  platform: Platform;
  name: string;
  requirement: string;
  assets: Asset[];
  comingSoon?: boolean;
}) {
  const enabled = assets.filter((asset) => !comingSoon && asset.kind === BETA_FORMATS[platform]);
  const disabled = assets.filter((asset) => !enabled.includes(asset));

  return (
    <div className="flex flex-col rounded-2xl border border-line bg-surface p-6">
      <h2 className="text-lg font-semibold">{name}</h2>
      <p className="mt-1 text-sm text-ink-3">{requirement}</p>

      {comingSoon ? (
        <div className="mt-5">
          <span className="inline-block rounded-full border border-accent/50 bg-accent-deep px-3 py-1 text-xs font-semibold text-accent">Coming soon</span>
          <p className="mt-3 text-sm leading-relaxed text-ink-2">The macOS build is still being prepared for general use.</p>
        </div>
      ) : enabled.length === 0 ? (
        <p className="mt-5 text-sm text-ink-3">
          {BETA_FORMATS[platform]} is not attached to this release yet.
        </p>
      ) : null}

      {assets.length > 0 ? (
        <div className="mt-5 flex flex-col gap-2">
          {enabled.map((asset, index) => (
            <DownloadButton key={asset.name} asset={asset} primary={index === 0} disabled={false} />
          ))}
          {disabled.map((asset) => (
            <DownloadButton key={asset.name} asset={asset} primary={false} disabled />
          ))}
        </div>
      ) : null}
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
        Version {latest.tag.replace(/^v/, "")}{latest.prerelease ? " (pre-release)" : ""}, released {published(latest)}.{" "}
        <Link className="text-accent hover:text-accent-2" href="/releases/">
          What changed
        </Link>
        .
      </p>
      <p className="mt-3 text-sm text-ink-3">
        During beta, only the Windows Portable ZIP and Linux AppImage are available here.
      </p>

      <div className="mt-10 grid gap-6 lg:grid-cols-3">
        {PLATFORMS.map((platform) => (
          <PlatformCard
            key={platform.id}
            platform={platform.id}
            name={platform.name}
            requirement={platform.requirement}
            comingSoon={platform.comingSoon}
            assets={latest.assets.filter(
              (asset) => asset.platform === platform.id,
            )}
          />
        ))}
      </div>

      <section className="mt-14 grid gap-8 sm:grid-cols-2">
        <div>
          <h2 className="font-medium">Unsigned beta builds</h2>
          <p className="mt-2 text-sm text-ink-2">
            These builds are not code signed. Windows SmartScreen may warn
            when opening the portable app. You can also build Familiar
            from source.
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
