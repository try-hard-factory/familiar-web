import Link from "next/link";

// A page that exists on purpose while its content does not.
//
// The alternative is a 404 behind a link in our own navigation, which
// reads as a broken site rather than an unfinished one. It says what
// will be here and offers the nearest thing that already exists, so a
// visitor who followed the link still leaves with something.
export function Soon({
  title,
  intro,
  meanwhile,
}: {
  title: string;
  intro: string;
  meanwhile: { href: string; label: string; note: string }[];
}) {
  return (
    <div className="mx-auto max-w-3xl px-4 py-20 sm:px-6">
      <p className="text-sm font-medium tracking-wide text-accent uppercase">
        In progress
      </p>
      <h1 className="mt-3 text-4xl font-semibold tracking-tight">{title}</h1>
      <p className="mt-5 text-lg text-ink-2">{intro}</p>

      {meanwhile.length > 0 ? (
        <>
          <h2 className="mt-12 font-semibold">In the meantime</h2>
          <ul className="mt-4 space-y-4">
            {meanwhile.map((item) => (
              <li
                key={item.href}
                className="rounded-xl border border-line bg-surface p-5"
              >
                {item.href.startsWith("/") ? (
                  <Link
                    className="font-medium text-accent hover:text-accent-2"
                    href={item.href}
                  >
                    {item.label}
                  </Link>
                ) : (
                  <a
                    className="font-medium text-accent hover:text-accent-2"
                    href={item.href}
                  >
                    {item.label}
                  </a>
                )}
                <p className="mt-1 text-sm text-ink-2">{item.note}</p>
              </li>
            ))}
          </ul>
        </>
      ) : null}
    </div>
  );
}
