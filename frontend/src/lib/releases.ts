// Release data, read from GitHub at BUILD time.
//
// Why not from the visitor's browser: the asset names carry the version
// (familiar-0.0.17-x86_64.AppImage), so there is no permanent
// /releases/latest/download/<name> URL to link to, and asking the
// GitHub API from the page would spend the visitor's own unauthenticated
// quota (60 requests an hour per address) and break the download buttons
// for anyone with JavaScript off.
//
// The cost of baking it in is that a new release does not appear until
// the site is rebuilt and deployed. That rebuild is triggered by the
// client repository: notify-site.yml there waits for a published
// release's packaging to finish, then sends a `familiar-release`
// repository dispatch to publish-images.yml here.

export const REPO_OWNER = "try-hard-factory";
export const REPO_NAME = "familiar";
export const REPO_URL = `https://github.com/${REPO_OWNER}/${REPO_NAME}`;

export type Platform = "windows" | "macos" | "linux";

export type Asset = {
  name: string;
  url: string;
  size: number;
  platform: Platform;
  /** "Installer", "AppImage", "Flatpak" - what the user is choosing between. */
  kind: string;
  /** Shown next to the button when it is not the whole story. */
  note?: string;
  /** Position within its platform, from the rule order below. GitHub
   *  returns assets in upload order, which is an accident of the CI
   *  matrix rather than an order a reader would pick. */
  rank: number;
};

export type Release = {
  tag: string;
  name: string;
  published: string;
  prerelease: boolean;
  notes: string;
  url: string;
  assets: Asset[];
};

type GitHubAsset = {
  name: string;
  browser_download_url: string;
  size: number;
};

type GitHubRelease = {
  tag_name: string;
  name: string | null;
  published_at: string;
  prerelease: boolean;
  draft: boolean;
  body: string | null;
  html_url: string;
  assets: GitHubAsset[];
};

// Ordered: the first rule that matches a filename wins, so the more
// specific extensions come before the ones they contain.
const RULES: {
  test: RegExp;
  platform: Platform;
  kind: string;
  note?: string;
}[] = [
  { test: /\.msi$/i, platform: "windows", kind: "Installer" },
  { test: /win(64)?.*\.zip$/i, platform: "windows", kind: "Portable ZIP" },
  {
    test: /\.dmg$/i,
    platform: "macos",
    kind: "Disk image",
    // Stated rather than discovered after downloading 40 MB: there is
    // no Intel build in the matrix at all.
    note: "Apple Silicon only",
  },
  { test: /\.AppImage$/i, platform: "linux", kind: "AppImage" },
  { test: /\.deb$/i, platform: "linux", kind: "Debian / Ubuntu" },
  { test: /\.rpm$/i, platform: "linux", kind: "Fedora / RHEL" },
  { test: /\.flatpak$/i, platform: "linux", kind: "Flatpak" },
  { test: /\.snap$/i, platform: "linux", kind: "Snap" },
  { test: /\.tar\.gz$/i, platform: "linux", kind: "Tarball" },
];

function classify(asset: GitHubAsset): Asset | null {
  for (const [rank, rule] of RULES.entries()) {
    if (rule.test.test(asset.name)) {
      return {
        rank,
        name: asset.name,
        url: asset.browser_download_url,
        size: asset.size,
        platform: rule.platform,
        kind: rule.kind,
        note: rule.note,
      };
    }
  }
  // Checksums, signatures and anything added later that this page has
  // no opinion about: left out of the buttons, still on the GitHub
  // release page, which every platform section links to.
  return null;
}

function toRelease(release: GitHubRelease): Release {
  return {
    tag: release.tag_name,
    name: release.name ?? release.tag_name,
    published: release.published_at,
    prerelease: release.prerelease,
    notes: release.body ?? "",
    url: release.html_url,
    assets: release.assets
      .map(classify)
      .filter((asset): asset is Asset => asset !== null)
      .sort((a, b) => a.rank - b.rank),
  };
}

async function fetchReleases(): Promise<GitHubRelease[]> {
  const headers: Record<string, string> = {
    Accept: "application/vnd.github+json",
    "X-GitHub-Api-Version": "2022-11-28",
  };
  // Present in CI, absent locally. Without it the build still works -
  // it just shares the runner's 60-per-hour quota.
  if (process.env.GITHUB_TOKEN) {
    headers.Authorization = `Bearer ${process.env.GITHUB_TOKEN}`;
  }

  const response = await fetch(
    `https://api.github.com/repos/${REPO_OWNER}/${REPO_NAME}/releases?per_page=30`,
    { headers },
  );
  if (!response.ok) {
    throw new Error(
      `GitHub answered ${response.status} ${response.statusText} for the release list`,
    );
  }
  return (await response.json()) as GitHubRelease[];
}

/**
 * Every published release, newest first. Drafts are dropped;
 * pre-releases are kept and marked, because the beta download page may
 * offer them too.
 *
 * A failure here fails the build on purpose. A site that silently
 * deploys with no download buttons is worse than one that does not
 * deploy.
 */
export async function getReleases(): Promise<Release[]> {
  const releases = await fetchReleases();
  return releases
    .filter((release) => !release.draft)
    .map(toRelease)
    .sort((a, b) => Date.parse(b.published) - Date.parse(a.published));
}

/** The newest published release, including a beta pre-release. */
export async function getLatestRelease(): Promise<Release | null> {
  const releases = await getReleases();
  return releases[0] ?? null;
}

export function formatSize(bytes: number): string {
  const mb = bytes / (1024 * 1024);
  return mb >= 10 ? `${Math.round(mb)} MB` : `${mb.toFixed(1)} MB`;
}
