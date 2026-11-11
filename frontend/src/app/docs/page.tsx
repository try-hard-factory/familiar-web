import type { Metadata } from "next";

import { Soon } from "@/components/soon";
import { ISSUES_URL, REPO_URL } from "@/lib/site";

export const metadata: Metadata = {
  title: "Documentation",
  description:
    "Documentation for familiar — how to use the canvas, groups, notes and project files.",
};

export default function DocsPage() {
  return (
    <Soon
      title="Documentation"
      intro="Nothing here yet. The plan is the parts that are not obvious from using it: keyboard shortcuts, how groups and notes behave, what a .fml file holds, and where your settings live."
      meanwhile={[
        {
          href: REPO_URL,
          label: "The README",
          note: "What the application is, how to build it, and what every command-line flag does.",
        },
        {
          href: `${REPO_URL}/blob/main/docs/fml_format_design.en.md`,
          label: "The .fml format",
          note: "The design document for the project file: what is inside one and why.",
        },
        {
          href: ISSUES_URL,
          label: "Ask",
          note: "A question that needed documentation is a documentation bug. Filing it is the fastest way to get this page written.",
        },
      ]}
    />
  );
}
