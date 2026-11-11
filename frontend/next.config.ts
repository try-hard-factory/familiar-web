import createMDX from "@next/mdx";
import type { NextConfig } from "next";

const nextConfig: NextConfig = {
  // The site is files. nginx or a CDN serves them, there is no Node
  // process in production, and the site therefore cannot fall over
  // independently of the telemetry backend it draws its numbers from.
  //
  // The cost, paid deliberately: anything baked in at build time needs
  // a trigger to rebuild. That is what the release workflow is for.
  output: "export",

  // Static export has no image optimiser to call at request time.
  images: { unoptimized: true },

  // Every page is a directory with an index.html, so a plain file
  // server resolves /download without rewrite rules.
  trailingSlash: true,

  pageExtensions: ["ts", "tsx", "md", "mdx"],

  turbopack: {
    rules: {
      "*.css": {
        loaders: ["@tailwindcss/turbopack"],
        as: "*.css",
      },
    },
  },
};

const withMDX = createMDX({});

export default withMDX(nextConfig);
