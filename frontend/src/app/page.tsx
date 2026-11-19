import Image from "next/image";
import Link from "next/link";

import { DiscordIcon, XIcon } from "@/components/social-icons";
import { BOOSTY_URL, LAVA_URL, REPO_URL, SITE_TAGLINE } from "@/lib/site";

// What the application actually does, taken from the features that are
// in the code - not a wish list. Anything not shipped does not belong
// on a landing page.
const FEATURES = [
  {
    title: "Reference above your work",
    body: "Keep the board always on top, adjust its opacity, and let clicks pass through to your drawing app.",
  },
  {
    title: "Notes that follow pictures",
    body: "Attach a note to an image and it follows through moves, transforms, groups, copies, and deletes.",
  },
  {
    title: "Groups inside groups",
    body: "Collect related references into groups, nest groups as deeply as you need, and see them in the hierarchy panel.",
  },
  {
    title: "Multiple projects in tabs",
    body: "Keep several boards open in one window. Each tab has its own project file, undo history, and unsaved state.",
  },
  {
    title: "Work that survives a crash",
    body: "Recovery keeps separate copies of changed boards and offers them back after an unclean exit.",
  },
  {
    title: "Edit without losing originals",
    body: "Crop, flip, scale, rotate, change opacity, or show grayscale. Reset transformations when you need to.",
  },
];

const CAPABILITIES = [
  {
    title: "Collect",
    items: ["Drag and drop files or images from a browser", "Paste images, files, or text", "Import camera RAW files and animated GIFs", "Optimize large images on import"],
  },
  {
    title: "Compose",
    items: ["Pan and zoom an endless canvas", "Arrange and normalize image sizes", "Crop, flip, and change opacity", "Group items and inspect the hierarchy"],
  },
  {
    title: "Keep and share",
    items: ["Open multiple projects in tabs", "Save editable .fml projects", "Export PNG, JPEG, or SVG scenes", "Use autosave and crash recovery"],
  },
];

function AppPreview() {
  return (
    <figure>
      <div className="relative aspect-[1.43] overflow-hidden rounded-2xl border border-line bg-surface shadow-[0_24px_80px_rgba(0,0,0,.18)]">
        <Image
          src="/familiar-app.jpg"
          alt="The Familiar desktop app with two project tabs and three cat reference images on its canvas"
          width={1920}
          height={1080}
          priority
          className="absolute max-w-none"
          style={{ width: "218%", height: "auto", left: "-36.4%", top: "-19.5%" }}
        />
      </div>
      <figcaption className="mt-3 text-sm text-ink-3">The Familiar desktop app, shown in the <Link href="/docs/#tutorial" className="text-accent hover:text-accent-2">video tutorial</Link>.</figcaption>
    </figure>
  );
}

export default function Home() {
  return (
    <>
      <section className="moonlight relative overflow-hidden">
        {/* The moon from the application's icon, as the one piece of
            atmosphere on the page. Behind the content and out of the
            accessibility tree: it says nothing a reader needs. */}
        <div
          aria-hidden
          className="pointer-events-none absolute -top-24 -right-20 h-[26rem] w-[26rem] rounded-full bg-[var(--halo-haze)] blur-3xl sm:-right-10"
        />
        <div
          aria-hidden
          className="pointer-events-none absolute top-6 right-10 hidden h-28 w-28 rounded-full bg-[var(--halo)] shadow-[var(--halo-glow)] lg:block"
        />
        <div className="relative mx-auto grid max-w-6xl items-center gap-12 px-4 pt-16 pb-20 sm:px-6 lg:grid-cols-[1.05fr_1fr] lg:pt-24">
          <div>
            <div className="mb-5 flex flex-wrap items-center gap-2">
              <span className="inline-flex rounded-full border border-accent/50 bg-accent-deep px-3 py-1 text-xs font-semibold tracking-wide text-accent uppercase">
                Open source · GPL-3.0
              </span>
              <a href="https://x.com/familiar_app" target="_blank" rel="noopener noreferrer" aria-label="Familiar on X" className="inline-flex items-center gap-1.5 rounded-full border border-line bg-page/70 px-3 py-1 text-xs font-medium text-ink-2 transition-colors hover:border-accent hover:text-accent"><XIcon />X</a>
              <a href="https://discord.gg/3672sNT5qA" target="_blank" rel="noopener noreferrer" aria-label="Familiar on Discord" className="inline-flex items-center gap-1.5 rounded-full border border-line bg-page/70 px-3 py-1 text-xs font-medium text-ink-2 transition-colors hover:border-accent hover:text-accent"><DiscordIcon />Discord</a>
            </div>
            <p className="text-sm font-medium tracking-wide text-accent uppercase">
              {SITE_TAGLINE}
            </p>
            <h1 className="mt-4 text-4xl leading-[1.08] font-semibold tracking-tight text-balance sm:text-5xl lg:text-6xl">
              Every reference you need, on one board.
            </h1>
            <p className="mt-6 max-w-xl text-lg text-ink-2">
              Collect, arrange and annotate reference images. Keep several
              projects open in tabs and your board over the app you draw in.
              Free, open source, and yours to keep.
            </p>

            <div className="mt-9 flex flex-wrap items-center gap-4">
              <Link
                href="/download/"
                className="rounded-lg bg-accent px-5 py-3 font-medium text-on-accent transition-colors hover:bg-accent-2"
              >
                Download for free
              </Link>
              <a
                href={REPO_URL}
                className="rounded-lg border border-line px-5 py-3 font-medium text-ink transition-colors hover:border-brand-soft hover:bg-surface"
              >
                Explore the source
              </a>
              <Link href="/docs/#tutorial" className="font-medium text-accent underline-offset-4 hover:underline">
                Watch the tutorial ↗
              </Link>
            </div>

            <ul aria-label="Platforms" className="mt-5 space-y-1 text-sm text-ink-3">
              <li>Linux</li>
              <li>Windows</li>
              <li>macOS (Apple Silicon) — coming soon</li>
            </ul>
          </div>

          <AppPreview />
        </div>
      </section>

      <section className="border-y border-line bg-surface/60">
        <div className="mx-auto max-w-6xl px-4 py-16 sm:px-6">
          <div className="max-w-2xl">
            <p className="text-sm font-medium tracking-wider text-accent uppercase">The toolkit</p>
            <h2 className="mt-2 text-2xl font-semibold tracking-tight sm:text-3xl">From first image to finished board</h2>
            <p className="mt-4 text-ink-2">Familiar covers the whole reference workflow. These are the main tools available in the application today.</p>
          </div>
          <div className="mt-10 grid gap-8 md:grid-cols-3">
            {CAPABILITIES.map((category) => (
              <div key={category.title}>
                <h3 className="text-lg font-semibold">{category.title}</h3>
                <ul className="mt-4 space-y-3 text-sm leading-relaxed text-ink-2">
                  {category.items.map((item) => <li key={item} className="flex gap-3"><span aria-hidden className="text-accent">✓</span>{item}</li>)}
                </ul>
              </div>
            ))}
          </div>
        </div>
      </section>

      <section className="mx-auto max-w-6xl px-4 py-16 sm:px-6">
        <h2 className="text-2xl font-semibold tracking-tight sm:text-3xl">
          What it does
        </h2>
        <div className="mt-10 grid gap-x-10 gap-y-9 sm:grid-cols-2 lg:grid-cols-3">
          {FEATURES.map((feature) => (
            <div key={feature.title}>
              <h3 className="font-medium text-ink">{feature.title}</h3>
              <p className="mt-2 text-ink-2">{feature.body}</p>
            </div>
          ))}
        </div>
        <Link href="/docs/" className="mt-10 inline-block text-sm font-medium text-accent hover:text-accent-2">Explore the full handbook →</Link>
      </section>

      <section className="mx-auto max-w-6xl px-4 pb-8 sm:px-6">
        <div className="rounded-2xl border border-line bg-surface p-8 sm:p-10">
          <h2 className="text-2xl font-semibold tracking-tight">
            Yours, not ours
          </h2>
          <div className="mt-6 grid gap-8 text-ink-2 sm:grid-cols-3">
            <p>
              Your boards are files on your disk. Nothing is uploaded,
              there is nothing to sign into, and the application works
              with no network at all.
            </p>
            <p>
              The only thing it ever sends is an install counter, and only
              after it asks you on first run.{" "}
              <Link className="text-accent hover:text-accent-2" href="/privacy/">
                What it sends
              </Link>
              .
            </p>
            <p>
              The counts it produces are{" "}
              <Link className="text-accent hover:text-accent-2" href="/stats/">
                published
              </Link>{" "}
              — the same numbers we see, as a lower bound, with nothing
              finer than a calendar day behind them.
            </p>
          </div>
        </div>
      </section>

      <section aria-labelledby="support-title" className="mx-auto max-w-6xl px-4 pb-8 sm:px-6">
        <div className="flex flex-col gap-6 rounded-2xl border border-line bg-surface p-8 sm:p-10 md:flex-row md:items-center md:justify-between">
          <div>
            <p className="text-sm font-medium tracking-wider text-accent uppercase">Open source</p>
            <h2 id="support-title" className="mt-2 text-2xl font-semibold tracking-tight">Support Familiar</h2>
            <p className="mt-3 max-w-xl text-ink-2">If Familiar helps your work, you can support its development.</p>
          </div>
          <div className="flex flex-wrap gap-3">
            <a href={LAVA_URL} target="_blank" rel="noopener noreferrer" className="rounded-lg bg-accent px-5 py-3 font-medium text-on-accent transition-colors hover:bg-accent-2">Support on Lava.top</a>
            <a href={BOOSTY_URL} target="_blank" rel="noopener noreferrer" className="rounded-lg border border-line px-5 py-3 font-medium text-ink transition-colors hover:border-brand-soft hover:bg-surface-2">Support on Boosty</a>
          </div>
        </div>
      </section>

    </>
  );
}
