import type { Metadata } from "next";
import Link from "next/link";

export const metadata: Metadata = {
  title: "Privacy",
  description: "What familiar sends, what its server stores, and how to turn the usage counter off.",
};

export default function PrivacyPage() {
  return (
    <div className="mx-auto max-w-4xl px-4 py-14 sm:px-6">
      <Link href="/docs/" className="text-sm font-medium text-accent hover:text-accent-2">← Handbook</Link>
      <article className="docs-prose privacy-prose mt-8">
        <h1>Privacy</h1>
        <p>familiar is a desktop application. Your boards, images, and notes stay on your computer. There is no account, and the application works without a network connection.</p>
        <p>One optional feature talks to familiar&apos;s own server: an anonymous count of installations and reports. This page describes what the software does. It is a plain-language description, not a legal document. Last updated 11 November 2026.</p>

        <h2>What is sent</h2>
        <p>At most once per calendar day, after the first-run choice, familiar sends a small request with three fields:</p>
        <table><thead><tr><th>Field</th><th>Meaning</th></tr></thead><tbody>
          <tr><td><code>schema</code></td><td>The report format number, currently 1.</td></tr>
          <tr><td><code>install_id</code></td><td>A random identifier created on this computer when reporting first runs.</td></tr>
          <tr><td><code>version</code></td><td>The version of familiar being used.</td></tr>
        </tbody></table>
        <pre><code>{'{"schema":1,"install_id":"0842050c-1917-462a-b2e5-9fbcdb75cebb","version":"0.1.0"}'}</code></pre>
        <p>The identifier is random. It is not derived from a serial number, MAC address, account, disk, or other hardware detail. It is created only once reporting is allowed; declining leaves no identifier behind. It lives beside the settings file, so reinstalling familiar or updating it normally keeps the same identifier. A new configuration folder gets a new one. Published “installations” therefore means configuration profiles that reported at least once, not people or computers.</p>
        <p>The request uses no cookies. Its User-Agent is fixed to <code>familiar-telemetry</code> and Accept-Language is fixed to <code>en</code>, rather than exposing your system locale or library version.</p>

        <h2>What is never sent</h2>
        <p>No file names or paths, images, canvas contents, board titles, notes, settings, name, email address, hardware details, operating system version, language, screen size, location, or crash data.</p>

        <h2>When it happens</h2>
        <p>A day on which you open familiar several times produces at most one report. A day on which you do not open it produces none. Nothing is sent before the first-run question has been answered.</p>
        <p>The checkbox in that dialog starts checked. Closing it with × keeps the checkbox&apos;s current answer; untick it before closing or continuing to decline. The answer is remembered and can later be changed in Settings.</p>

        <h2>What the server stores</h2>
        <p>The server keeps a salted SHA-256 hash of the installation ID, never the ID itself; the first and last calendar day it reported; and the last version reported. It also keeps daily counts by version. There is no time of day in the database.</p>
        <p>It stores no IP addresses, including in logs or hashes. The address is visible while the request is received and is used in memory for rate limiting. Those temporary limits are forgotten after their window passes or the server restarts.</p>

        <h2>What is public</h2>
        <p>The totals are public on the <Link href="/stats/">statistics page</Link> and through a JSON endpoint. Nothing about an individual installation is published. The count is a lower bound because reporting is optional; the open endpoint also means it is not a precise measurement.</p>

        <h2>Turning it off</h2>
        <p>In Settings, disable <strong>Send the anonymous count</strong>. The change takes effect immediately. Turning it off cannot remove previous counts because the server does not retain an identifier that can be matched back to your installation.</p>
        <p>The counter can be compiled out entirely. Builds without a configured server address send nothing. Packages from a distribution may be configured by that package maintainer.</p>
      </article>
      <p className="mt-10 border-t border-line pt-6 text-sm text-ink-3">This page is maintained from the application&apos;s <a className="text-accent hover:text-accent-2" href="https://github.com/try-hard-factory/familiar/blob/main/PRIVACY.md">source privacy description</a>.</p>
    </div>
  );
}
