import type { Metadata } from "next";

import { Soon } from "@/components/soon";
import { REPO_URL } from "@/lib/site";

export const metadata: Metadata = {
  title: "Release notes",
  description: "What changed in each release of familiar.",
};

export default function ReleasesPage() {
  return (
    <Soon
      title="Release notes"
      intro="Not here yet. Every release already carries its own notes on GitHub; this page will collect them so you can read the history without leaving the site."
      meanwhile={[
        {
          href: `${REPO_URL}/releases`,
          label: "Releases on GitHub",
          note: "Every version, its notes, and the files it shipped.",
        },
        {
          href: "/download/",
          label: "Download the latest",
          note: "The current release for Linux, Windows and macOS, with its date and file sizes.",
        },
      ]}
    />
  );
}
