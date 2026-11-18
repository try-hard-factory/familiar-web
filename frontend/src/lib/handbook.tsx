import type { ReactNode } from "react";
import Link from "next/link";

export type HandbookSection = {
  id: string;
  title: string;
  content: ReactNode;
};

export type HandbookChapter = {
  slug: string;
  title: string;
  summary: string;
  sections: HandbookSection[];
};

export const handbook: HandbookChapter[] = [
  {
    slug: "getting-started",
    title: "Getting started",
    summary: "Make your first board and learn where your work lives.",
    sections: [
      {
        id: "first-board",
        title: "Your first board",
        content: <>
          <p>familiar is a canvas for the images you keep beside your work. Drop image files onto the window, paste an image from your clipboard, or use <strong>Insert → Images</strong>. Drag pictures to arrange them, and use the mouse wheel to zoom around the pointer.</p>
          <ol>
            <li>Drop a few images onto the empty canvas.</li>
            <li>Move and resize them with the selection handles.</li>
            <li>Press <kbd>Ctrl</kbd> + <kbd>S</kbd> to save the board as an <code>.fml</code> file.</li>
          </ol>
          <p>The board stays on your computer. familiar has no account and does not upload your images.</p>
        </>,
      },
      {
        id: "tabs",
        title: "Work with several boards",
        content: <>
          <p>Each tab has its own canvas, file, undo history, and unsaved state. Open an existing <code>.fml</code> file with <kbd>Ctrl</kbd> + <kbd>O</kbd>, or start another tab with <kbd>Ctrl</kbd> + <kbd>E</kbd>. Opening a file that is already open switches to its tab.</p>
          <p>Use <strong>Save As</strong> when you want a separate copy. A flat image exported from a board cannot be opened again as an editable scene; keep the <code>.fml</code> file for that.</p>
        </>,
      },
      {
        id: "next",
        title: "Where to go next",
        content: <>
          <p>Learn the <Link href="/docs/navigation/">canvas and window controls</Link>, then see how to <Link href="/docs/images/">work with images</Link> and <Link href="/docs/notes-and-groups/">organize notes and groups</Link>. The <Link href="/docs/keyboard-shortcuts/">shortcut guide</Link> lists useful defaults and explains how to change them.</p>
        </>,
      },
    ],
  },
  {
    slug: "navigation",
    title: "Canvas and window",
    summary: "Pan, zoom, select, and keep references visible while you draw.",
    sections: [
      {
        id: "move-around",
        title: "Move around the canvas",
        content: <>
          <p>Pan to move the view without moving any pictures. The mouse wheel zooms toward the pointer. Use <strong>Fit Scene</strong> to see everything or <strong>Fit Selection</strong> to focus on selected items. Zoom and pan controls can be rebound in Settings.</p>
          <p>The canvas is effectively endless: you can place references where they make sense for a project instead of fitting them on a fixed page.</p>
        </>,
      },
      {
        id: "selection",
        title: "Select and transform",
        content: <>
          <p>Click an item to select it. Drag a selection area to work with several items. Move items directly; use their handles to resize or rotate. <kbd>Ctrl</kbd> + <kbd>Z</kbd> undoes a change, and <kbd>Ctrl</kbd> + <kbd>Shift</kbd> + <kbd>Z</kbd> redoes it.</p>
          <p>Crop, flip, opacity, and grayscale are available for images. Crop is reversible: <strong>Reset Crop</strong> reveals the hidden area again.</p>
        </>,
      },
      {
        id: "overlay",
        title: "Keep a reference over your drawing app",
        content: <>
          <p><strong>Always On Top</strong> keeps familiar above other windows. <strong>Transparent To Mouse</strong> lets clicks and scrolling pass through to the app underneath; familiar turns Always On Top on with it. You can also adjust the window&apos;s opacity.</p>
          <p>To leave mouse transparency, focus familiar from the taskbar or dock, or use its shortcut. The menu and tab bar can auto-hide when you want more room for the board.</p>
        </>,
      },
    ],
  },
  {
    slug: "images",
    title: "Images and animation",
    summary: "Import references, change their appearance, and inspect color.",
    sections: [
      {
        id: "import",
        title: "Bring images in",
        content: <>
          <p>Drop files onto the canvas, paste images or files copied elsewhere, or use <strong>Insert Images</strong> for a batch. Pasting plain text creates a note. You can also drop an image from a browser; familiar can download a direct image URL.</p>
          <p>Camera RAW files open through a dedicated import dialog. The <strong>RAW Import</strong> setting can remember your choice. For images larger than 4096 pixels on the long side, <strong>Auto Optimize Imported Images</strong> can downscale on import. The original file on disk is never modified.</p>
        </>,
      },
      {
        id: "edit",
        title: "Edit without losing the original",
        content: <>
          <p>Crop by dragging the crop edges and confirming. <strong>Reset Crop</strong> restores the hidden area. Flip horizontally or vertically, change opacity, or toggle grayscale for display. Reset commands let you return scale, rotation, flip, and crop to their imported state.</p>
          <p><strong>Duplicate</strong> makes an offset copy without using the clipboard. <strong>Raise to Top</strong> and <strong>Lower to Bottom</strong> control how overlapping images are stacked.</p>
        </>,
      },
      {
        id: "gif",
        title: "Animated GIFs",
        content: <>
          <p>An animated GIF stays animated on the canvas. Select it to use the playback toolbar for play, pause, frame navigation, and speed. familiar keeps the original GIF bytes in the <code>.fml</code> project rather than saving only one still frame.</p>
        </>,
      },
      {
        id: "color",
        title: "Color tools",
        content: <>
          <p><strong>Show Color Gamut</strong> opens a wheel showing colors used in the selected image. <strong>Sample Color</strong> reads the color under the pointer and copies its hex value. These tools inspect the reference without changing it.</p>
        </>,
      },
    ],
  },
  {
    slug: "notes-and-groups",
    title: "Notes, groups, and hierarchy",
    summary: "Attach ideas to references and build boards with nested groups.",
    sections: [
      {
        id: "notes",
        title: "Write a note",
        content: <>
          <p>Press <kbd>Ctrl</kbd> + <kbd>N</kbd> to place a text note at the pointer. Notes can use formatting, lists, links, font controls, and colors from the floating text toolbar. Resize the text field in edit mode or use Auto Size to fit its contents.</p>
          <p>With exactly one picture selected, a new note attaches to that picture. It follows the picture when it moves, scales, rotates, or joins a group. Copying or deleting the picture includes its attached notes in the same action.</p>
        </>,
      },
      {
        id: "groups",
        title: "Group related items",
        content: <>
          <p>Select two or more items and press <kbd>Ctrl</kbd> + <kbd>G</kbd>. A group moves, scales, and rotates its contents together. Groups can contain other groups. The group toolbar controls its fill color, lock state, and whether dropped items join it.</p>
          <p>If you select one existing group plus loose items, Group adds those items to it. Selecting multiple groups can create a group of groups. <kbd>Ctrl</kbd> + <kbd>Shift</kbd> + <kbd>G</kbd> removes one layer of grouping; it does not dissolve every nested group.</p>
        </>,
      },
      {
        id: "hierarchy",
        title: "Use the Hierarchy panel",
        content: <>
          <p>The Hierarchy panel shows the current scene as a tree. Select or rename items there, and drag them into or out of groups. This is useful when items overlap on the canvas or when a group is locked.</p>
          <p>When a group is locked, a click on a child normally selects the group. Double-click to work inside it, or change the lock state from the group toolbar.</p>
        </>,
      },
    ],
  },
  {
    slug: "arranging",
    title: "Arrange a board",
    summary: "Lay out images quickly and make their sizes consistent.",
    sections: [
      {
        id: "arrange",
        title: "Arrange items",
        content: <>
          <p>Choose <strong>Optimal</strong> to pack items with little empty space, or <strong>Horizontal</strong>, <strong>Vertical</strong>, or <strong>Square</strong> for regular layouts. The latter three sort by file name. <strong>Arrange Gap</strong> in Settings controls spacing.</p>
          <p>Arrangement applies to the selection. With nothing selected it applies to the scene; with exactly one group selected it arranges that group&apos;s contents.</p>
        </>,
      },
      {
        id: "normalize",
        title: "Normalize sizes",
        content: <>
          <p><strong>Normalize Height</strong> or <strong>Normalize Width</strong> scales items toward the selection&apos;s average height or width. <strong>Normalize Size</strong> equalizes their area, so wide and tall pictures have similar visual weight. Aspect ratios are preserved. Select at least two items first.</p>
        </>,
      },
      {
        id: "layers",
        title: "Manage overlapping items",
        content: <>
          <p>Use <strong>Raise to Top</strong> or <strong>Lower to Bottom</strong> to change the stack. The order within a multi-item selection is kept. Groups and their children can also be inspected in the <Link href="/docs/notes-and-groups/#hierarchy">Hierarchy panel</Link>.</p>
        </>,
      },
    ],
  },
  {
    slug: "files-and-recovery",
    title: "Save, export, and recover",
    summary: "Keep an editable board, share a flat image, and restore work after a crash.",
    sections: [
      {
        id: "fml",
        title: "Save an editable project",
        content: <>
          <p><kbd>Ctrl</kbd> + <kbd>S</kbd> saves the current tab as a <code>.fml</code> file. It contains the scene layout, embedded images, notes, groups, transforms, and crops. It is a documented ZIP archive with a manifest, so the format is inspectable.</p>
          <p>Use <strong>Save As</strong> to continue in a different file. Each tab keeps its own file and unsaved state.</p>
        </>,
      },
      {
        id: "export",
        title: "Export a result",
        content: <>
          <p><strong>Export Scene</strong> renders the board into a PNG, JPEG, or SVG. This is a flat result for sharing, not an editable project. <strong>Export Images</strong> writes the pictures from the board into a folder as separate files, without the layout.</p>
          <p>Keep your <code>.fml</code> file if you want to rearrange the board later.</p>
        </>,
      },
      {
        id: "autosave",
        title: "Autosave and crash recovery",
        content: <>
          <p><strong>Autosave</strong> is optional and off by default. When enabled, it writes changed tabs back to their own files on a timer. New tabs that have never been saved have no file to write to, so Autosave skips them.</p>
          <p><strong>Crash recovery</strong> is separate and always on. It saves modified tabs to a recovery folder every 30 seconds. After an unclean exit, familiar offers a checklist of scenes to restore. Closing the dialog makes no decision; you can answer later.</p>
        </>,
      },
    ],
  },
  {
    slug: "settings-and-shortcuts",
    title: "Settings and shortcuts",
    summary: "Change controls, appearance, performance, and privacy choices.",
    sections: [
      {
        id: "settings",
        title: "Find a setting",
        content: <>
          <p>Open Settings with <kbd>Ctrl</kbd> + <kbd>U</kbd>. Its Performance, Colors, and Keyboard Shortcuts pages share a search box. Hover over a row for an explanation. <kbd>Ctrl</kbd> + double-click a setting to restore that one default, or use Restore Defaults for the whole set.</p>
          <p>Import and Export move the settings as a single JSON file. Settings are separate from your <code>.fml</code> board files.</p>
        </>,
      },
      {
        id: "shortcuts",
        title: "Rebind controls",
        content: <>
          <p>The Keyboard Shortcuts page lists commands and mouse or wheel controls with their defaults. You can add more than one binding for an action and resolve conflicts there. Your custom binding may differ from the defaults shown in this handbook.</p>
          <p>See the <Link href="/docs/keyboard-shortcuts/">shortcut reference</Link> for common starting points.</p>
        </>,
      },
      {
        id: "privacy",
        title: "Usage counter",
        content: <>
          <p>On first run familiar asks whether to send an anonymous usage count. The dialog&apos;s checkbox starts checked; untick it to decline. You can change the choice later under Performance. The app sends at most one report per day, containing a random installation ID and its version, with no image or board contents.</p>
          <p>Read the complete <Link href="/privacy/">privacy description</Link> for the exact payload and what the server stores.</p>
        </>,
      },
    ],
  },
  {
    slug: "keyboard-shortcuts",
    title: "Keyboard shortcuts",
    summary: "Useful defaults for files, editing, notes, groups, and window modes.",
    sections: [
      {
        id: "files",
        title: "Files and history",
        content: <>
          <dl className="shortcut-list"><div><dt>New scene</dt><dd>Ctrl + E</dd></div><div><dt>Open</dt><dd>Ctrl + O</dd></div><div><dt>Save</dt><dd>Ctrl + S</dd></div><div><dt>Save As</dt><dd>Ctrl + Shift + S</dd></div><div><dt>Undo</dt><dd>Ctrl + Z</dd></div><div><dt>Redo</dt><dd>Ctrl + Shift + Z</dd></div></dl>
        </>,
      },
      {
        id: "edit",
        title: "Edit the board",
        content: <>
          <dl className="shortcut-list"><div><dt>Copy / paste</dt><dd>Ctrl + C / Ctrl + V</dd></div><div><dt>Duplicate</dt><dd>Ctrl + D</dd></div><div><dt>New note</dt><dd>Ctrl + N</dd></div><div><dt>Group</dt><dd>Ctrl + G</dd></div><div><dt>Ungroup</dt><dd>Ctrl + Shift + G</dd></div><div><dt>Hierarchy</dt><dd>Ctrl + J</dd></div></dl>
        </>,
      },
      {
        id: "window",
        title: "Window and settings",
        content: <>
          <dl className="shortcut-list"><div><dt>Always On Top</dt><dd>Ctrl + Shift + A</dd></div><div><dt>Transparent To Mouse</dt><dd>Ctrl + T</dd></div><div><dt>Settings</dt><dd>Ctrl + U</dd></div></dl>
          <p className="mt-6">This page shows useful defaults. For the complete list of shortcuts and mouse gestures, open <strong>Settings → Keyboard Shortcuts</strong> in familiar. There you can see and change the bindings active on your computer.</p>
        </>,
      },
    ],
  },
];

export function chapterHref(slug: string): string {
  return `/docs/${slug}/`;
}

export function getChapter(slug: string): HandbookChapter | undefined {
  return handbook.find((chapter) => chapter.slug === slug);
}
