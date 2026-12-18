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

## Verso under Inkwell

Verso reads well from the stock UI, but it will not launch under Inkwell. Its
launcher begins with a `powerd` check that needs `lipc-get-prop`, a stock-root
binary that Inkwell's Alpine root does not have, so it reads the state as empty
("the Kindle isn't awake") and exits before starting the reader. The rest of
the launcher also assumes the Amazon framework is there to pause and restore.

Asked upstream whether a replacement home screen is in scope, and offered a
launcher patch that skips the check when `lipc-get-prop` is missing:
[ShaderCompilation/Verso#102](https://github.com/ShaderCompilation/Verso/issues/102).
Nothing to test on the device until they answer.

## Still open

- The visual check of the home screen and clock after the timezone change.
- The Books line-height/paragraph-spacing verdict, from reading a real book.
- Verso's answer on Inkwell support.

## Removing the extra readers

Plugged the Kindle into the Mac (it mounts as a USB drive at `/Volumes/Kindle`)
and cleared out everything except Verso and Inkwell's own apps. Backed up
first, as zstd tarballs in `~/Backups/kindle-apps/2026-12-17/`: KOReader
(116 MB), ShamsaInk (16 MB), CrossPoint (4.9 MB). Then deleted `/koreader`,
`/shamsaink`, `/crosspoint`, their KUAL extensions and their library
scriptlets, and the leftover `.sdr` folders.

Kept: Verso (73 MB, launches from the library), Inkwell and the Library app,
the Kindle's own folders, KUAL with its tooling (kterm, MRInstaller,
renameotabin, kindlefetch), the six fonts, and AnkINK for now — it is an Anki
review client, not a reader, and 49 MB.

## Dashboard: the to-do lines and AI usage

The reading and to-do lines were being fetched and written to
`linux/dashboard.cache` all along, but the screen showed only weather and
calendar. Cause: `dashboard.c` draws the lines section only when
`dashboard.conf` has a `server =` key — the example config ships with it
commented out, and the app computes that flag at start. Fixed with
`server = local` (the fetch script now ignores a base that is not an http URL)
and the title switches to `AI usage & reading`.

AI usage comes from CodexBar on the Mac. `scripts/ai-usage-endpoint.py` serves
`/usage` on port 8787 with a token from `~/.config/inkwell/ai-usage-token`,
runs `codexbar usage --format json` at most once a minute, and answers with the
label/value rows the Dashboard wants. It runs as the LaunchAgent
`app.jellydn.inkwell-ai-usage`, so a reboot does not stop it; a LaunchAgent has
no Homebrew in `PATH`, so the script falls back to `/opt/homebrew/bin/codexbar`.
The device asks for it from `dashboard-fetch` with a short timeout and appends
the rows above the reading lines; when the Mac is asleep the section falls back
to `Reading & to-do`.

The running Dashboard had to be reopened to read the new config — it loads
`dashboard.conf` once, at start.

## Screenshots without a screenshot button

Inkwell has no capture command, but the framebuffer is just a file. Over SSH:

```sh
ssh root@kindle 'dd if=/dev/fb0 bs=1088 count=1448 2>/dev/null | gzip -1' > fb.gz
gzip -dc fb.gz > fb.raw
magick -size 1088x1448 -depth 8 gray:fb.raw -crop 1072x1448+0+0 +repage -rotate -90 screen.png
```

The panel is 1088x1448 but only 1072 px are visible, so the dump is cropped
before anything else. Each app draws in its own orientation — the home screen
is portrait and needs no rotation, the Dashboard is landscape and needs -90 —
so a dump that looks like scrambled noise usually just has the wrong rotation.
The read fails silently after standby: the buffer comes back blank, which is
why the same command worked at 16:57 and produced an empty file at 16:56 after
the device had slept.

## Battery: 30% overnight, and the file behind it

The Settings graph and `linux/battery.log` (one sample every ten minutes)
showed 29% lost over 42 hours, with long runs of 6% an hour — about 1% every
ten minutes, in a straight line, day and night. A suspended Kindle loses a
percent or two a day.

`/mnt/us/linux/ssh-wifi.awake` was created at 15:00 on 2026-12-16, two minutes
before the first fast sample. It is the SSH app's "Keep on while asleep"
toggle: `stay_awake()` in `sleep.h` skips the `mem` write to
`/sys/power/state`, so the screen shows the sleep picture while CPU, RAM and
Wi-Fi keep running. Removing the file restored suspend; SSH over Wi-Fi stays
enabled, but the Kindle is now unreachable while asleep until the power button
is pressed.

Worth keeping in mind for every later test: a single toggle here is worth more
than any app's CPU use.
