import Image from "next/image";
import Link from "next/link";

import { REPO_URL, SITE_TAGLINE } from "@/lib/site";

// What the application actually does, taken from the features that are
// in the code - not a wish list. Anything not shipped does not belong
// on a landing page.
const FEATURES = [
  {
    title: "An endless canvas",
    body: "Drop images anywhere, pan, zoom, scale and rotate them. The board is as big as the work needs.",
  },
  {
    title: "Groups inside groups",
    body: "Collect related references into a group, and groups into groups, nested as deep as you want. Move one and everything inside follows.",
  },
  {
    title: "Notes pinned to a picture",
    body: "Attach text to a reference instead of to a corner of the board. The note travels with the image it belongs to.",
  },
  {
    title: "Animated references",
    body: "Animated GIFs play on the canvas, so motion reference sits beside the stills it belongs with.",
  },
  {
    title: "Boards that survive a crash",
    body: "Work is saved to a .fml project file, autosaved while you work, and offered back after an unclean exit.",
  },
  {
    title: "Out of the way",
    body: "Adjustable window transparency and always-on-top, so the board can sit over the thing you are drawing in.",
  },
];

function BoardComposition() {
  // Decorative, and deliberately abstract rather than a mock screenshot
  // of an application that has none taken yet: cards on a canvas, which
  // is what the thing is.
  // TODO: replace with real screenshots once they exist (they are on the
  // pre-release checklist).
  const cards = [
    {
      position: "-rotate-6 top-4 left-2 h-40 w-32 sm:h-52 sm:w-44",
      tint: "from-brand to-surface-2",
    },
    {
      position: "rotate-3 top-16 left-28 h-52 w-44 sm:h-64 sm:w-56 sm:left-44",
      tint: "from-brand-soft to-brand",
    },
    {
      position: "-rotate-2 top-2 right-6 h-36 w-28 sm:h-44 sm:w-36",
      tint: "from-accent-deep to-surface-2",
    },
    {
      position: "rotate-6 bottom-6 right-2 h-44 w-36 sm:h-56 sm:w-48",
      tint: "from-brand to-surface",
    },
  ];
  return (
    <div
      aria-hidden
      className="canvas-grid relative h-[22rem] overflow-hidden rounded-2xl border border-line bg-surface sm:h-[26rem]"
    >
      {cards.map((card) => (
        <div
          key={card.position}
          className={`absolute overflow-hidden rounded-lg border border-brand-soft/40 bg-gradient-to-br shadow-2xl shadow-black/40 ${card.tint} ${card.position}`}
        >
          {/* The light edge a framed picture catches - enough to read as
              an image rather than a grey rectangle, without pretending
              to be one. */}
          <div className="h-full w-full bg-gradient-to-t from-black/40 via-transparent to-ink/10" />
        </div>
      ))}
      <div className="absolute bottom-8 left-1/2 flex -translate-x-1/2 items-center gap-3 rounded-xl border border-accent-deep bg-page/90 px-4 py-3 shadow-2xl shadow-black/40">
        <Image
          src="/icon.png"
          alt=""
          width={36}
          height={36}
          className="rounded-lg"
        />
        <div className="text-xs leading-tight">
          <p className="font-medium text-ink">references.fml</p>
          <p className="text-ink-3">14 images · 3 groups</p>
        </div>
      </div>
    </div>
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
            <p className="text-sm font-medium tracking-wide text-accent uppercase">
              {SITE_TAGLINE}
            </p>
            <h1 className="mt-4 text-4xl leading-[1.08] font-semibold tracking-tight text-balance sm:text-5xl lg:text-6xl">
              Every reference you need, on one board.
            </h1>
            <p className="mt-6 max-w-xl text-lg text-ink-2">
              Collect, arrange and annotate reference images on a canvas
              that does not get in the way. Free, open source, and yours
              to keep — no account, no cloud, no subscription.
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
                View the source
              </a>
            </div>

            <p className="mt-5 text-sm text-ink-3">
              Linux · Windows · macOS (Apple Silicon) · GPL-3.0
            </p>
          </div>

          <BoardComposition />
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

      <section className="mx-auto max-w-6xl px-4 py-16 text-center sm:px-6">
        <h2 className="text-3xl font-semibold tracking-tight text-balance">
          Put your references where you can see them.
        </h2>
        <Link
          href="/download/"
          className="mt-8 inline-block rounded-lg bg-accent px-6 py-3 font-medium text-on-accent transition-colors hover:bg-accent-2"
        >
          Download familiar
        </Link>
      </section>
    </>
  );
}
