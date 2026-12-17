# 2026-12-17 — a catalogue on the device, and a fix to test

## The Kindle gets an OPDS client

Inkwell's Books app has no catalogue: it opens files. BookOrbit serves OPDS at
`/api/v1/opds`, but nothing on the device spoke OPDS, and the Browser app
fetches pages as text, so it cannot save a file.

So: a `Library` app, 556 lines of C on the same pattern as `Todo` and Inkwell's
own arXiv app — the Inkwell UI library for drawing, `curl` for the network.
List, search, page, and a tap downloads the EPUB/PDF into
`/mnt/us/documents` and opens it in Books. See
[../docs/library-app.md](../docs/library-app.md).

What took the thought: BookOrbit's OPDS does not accept the web login. It has
its own users (`POST /api/v1/opds-users`) and Basic auth on every route,
including the download links.

## Apple Books, one direction

The Mac's Apple Books library is stored as _unpacked_ EPUB folders, which is
why nothing can be dragged out of it. `scripts/sync-apple-books.sh` repacks
them: 18 of 19 books copied (350 MB total), the 19th is a DRM'd store
purchase. See [../docs/apple-books-sync.md](../docs/apple-books-sync.md).

A useful trap: `mutool info` prints `cannot find version marker` for every
EPUB on this build, including ones Books reads daily. Rendering a page is the
only honest check.

## CrossPoint v0.3.2

The PW4 freeze report (issue #10) got an answer: v0.3.2 removes the power-key
grab that happened during input setup, logs each input device before opening
it, and adds a 45-second start-up watchdog that should return the screen to
the Kindle UI instead of leaving it frozen.

Installed on the device and tested from the stock UI. Still frozen, one stage
later: input setup now completes, and the log stops right after
`Device: Kindle PaperWhite 4`, in the settings block before any display work.
The app wrote its one-time markers but not the log line after them, so it stops
on a write to the userstore — a loop-mounted vfat (`/dev/loop0` on
`/dev/mmcblk1p10`). The watchdog left no message and no screen: it logs to the
same filesystem and waits by grepping the same file.

Reported with the log:
[#10 comment](https://github.com/chamnit/crosspoint-kindle/issues/10#issuecomment-7792275822).
Same binary boots in ~0.3 s under Inkwell, where the Amazon stack is not
running, so the difference is the environment, not the build.

## Still open

- The visual check of the home screen and clock after the timezone change.
- The Books line-height/paragraph-spacing verdict, from reading a real book.
