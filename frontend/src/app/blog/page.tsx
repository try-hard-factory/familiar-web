import type { Metadata } from "next";

import { Soon } from "@/components/soon";
import { ISSUES_URL, REPO_URL } from "@/lib/site";

export const metadata: Metadata = {
  title: "Blog",
  description: "Notes on building familiar.",
};

export default function BlogPage() {
  return (
    <Soon
      title="Blog"
      intro="No posts yet. When there are, they will be about building the thing: what broke, what the alternatives were, and why one of them won."
      meanwhile={[
        {
          href: `${REPO_URL}/commits/main`,
          label: "The commit log",
          note: "The unedited version of the same story.",
        },
        {
          href: ISSUES_URL,
          label: "Issues",
          note: "What is being worked on, and what is being argued about.",
        },
      ]}
    />
  );
}
