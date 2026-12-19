# Reader comparison on a Paperwhite 4 under Inkwell

All readers were tried on the same PW4 with Inkwell running. None of these is
a recommendation to replace Books; the point is which ones can even run.

**Device state (2026-12-19):** Verso (stock UI), Inkwell's own apps, and
CrossPoint, updated on 2026-12-19 to build `ea8b0f5` (exit watchdog) for
issue #10.
KOReader and ShamsaInk were removed on 2026-12-17; tarballs are in
`~/Backups/kindle-apps/2026-12-17/` (koreader, shamsaink) if needed again.

| Reader                             | What it is                                                             | Can it run under Inkwell?                                      | Result                                                                                                                            |
| ---------------------------------- | ---------------------------------------------------------------------- | -------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------- |
| **Inkwell Books**                  | Inkwell's own app, MuPDF rendering                                     | Yes, native                                                    | Works. The baseline: EPUB/PDF/MOBI/FB2, 8 sizes, justified + hyphenated, per-book position, PDF columns mode                      |
| **CrossPoint (crosspoint-kindle)** | Static ARM/musl port of the ESP32 reader's simulator HAL, FBInk output | Yes, from the launcher                                   | Works under Inkwell (0.3 s). Starts from KUAL in the stock UI; **an exit can hang**: on build ea8b0f5 the watchdog gives the UI back, but the app keeps running until a reboot (2026-12-19); see below |
| **KOReader**                       | Stock Kindle build on the userstore (v2026.03)                         | Only with hacks                                                | Needs `/mnt/us` remounted exec and the stock glibc loader via the `kindle` chroot. It started and then hung; removed 2026-12-17   |
| **ShamsaInk**                      | Farsi-first EPUB reader (Go + Rust)                                    | Tried from the launcher                                        | Drew its library (2.1 s) and then hung, no error in its log; removed 2026-12-17                                                   |
| **Verso**                          | Rust EPUB/PDF reader with dictionaries and highlights                  | Built for the stock UI only                                    | Reads well from the stock UI (user-tested). **Owner's pick for the best reading experience overall** (2026-12-18). Under Inkwell its launcher exits at the first `powerd` check; upstream question filed |
| **AnkINK**                         | Anki review client                                                     | No                                                             | Draws through Amazon's Mesquite browser, which only exists in the stock UI. Installed for stock-UI use                            |

## The lesson

Readers that draw straight to the framebuffer through **FBInk** and keep
their own touch loop (CrossPoint) work. Readers that pause Amazon's framework
and expect **powerd/lipc** events (KOReader, ShamsaInk) draw once and then
hang waiting for input or power events that never arrive under Inkwell.

A related trap: crosspoint-kindle froze when started from **KUAL in the stock
UI** on this PW4. Reported upstream as
[chamnit/crosspoint-kindle#10](https://github.com/chamnit/crosspoint-kindle/issues/10);
under Inkwell it works.

v0.3.2 (2026-12-16) answered that report: the power-key probe that grabbed the
input device is gone, the log names every input device before opening it, and
a 45-second start-up watchdog (`CPK_START_TIMEOUT`) is meant to hand the screen
back on a hung start. It was installed on this PW4 (9.1 MB at
`/mnt/us/extensions/crosspoint`, plus the "CrossPoint Reader" scriptlet and
six fonts) and removed again on 2026-12-17 (tarball in
`~/Backups/kindle-apps/2026-12-17/`).

Tested it from the stock UI: **still freezes, one stage later.** The input
stall is gone (power key and touch both found, no grab), but the log stops
right after `Device: Kindle PaperWhite 4` — inside the settings block, before
any display work. Both one-time marker files (`.kindle-library-3`,
`.crosspoint/library.dirty`) were written at the same minute, yet the log line
that follows them never appeared and `.kindle-defaults-1` never was written:
the app stops on or right after a write to `/mnt/us`. That is the interesting
part — `/mnt/us` is a loop-mounted vfat (`/dev/loop0` on `/dev/mmcblk1p10`), and
the start-up watchdog writes its message to a log on the same filesystem, so a
stalled write there would also explain why the watchdog never restored the UI
and a 40-second power-button reset was needed again.

Reported with the log and the narrowing:
[#10 comment](https://github.com/chamnit/crosspoint-kindle/issues/10#issuecomment-7792275822).

Build `1df1b8d` from [Actions run 50120409893](https://github.com/chamnit/crosspoint-kindle/actions/runs/50120409893)
(2026-12-17) fixed it. That build does the three things the report asked for and
one it only guessed at: start-up lines go to `/tmp` until the first frame, the
watchdog touches only `/tmp` and `/proc` and gives the UI back before any write
to `/mnt/us`, its thread dumps land in `/tmp/crosspoint-watchdog.txt`, and the
launcher moves itself out of a cgroup freezer before starting the app — the
maintainer's theory for why the stops were always ~0.3 s in.

Installed the same way (extension, scriptlet, probe scriptlet) and **it runs
from the stock UI**. The start-up freeze is gone.

**A second freeze remains on exit.** The 2026-12-18 session ran for about three
minutes (settings screens and the Home menu; no book was opened). The log ends
at `exit requested from the menu`: the app never printed `bye`, the launcher
never printed `CrossPoint exited normally`, and the cleanup trap never wrote
`== cleanup`. The stock UI stayed paused, so the old CrossPoint frame remained
on screen. That is the same pattern as the original start-up freeze — a stop in
the exit path, then no UI restore — but at a different point.

`scripts/crosspoint-exit-watchdog.patch` patches the launcher: it resumes
awesome and cvm with signals as the *first* cleanup step (before any lipc or
upstart call), traces each step in `/tmp/crosspoint-cleanup.log`, and kills the
app 20 s after the exit request if `wait()` has not returned, saving its thread
states to `/tmp/crosspoint-exit-watchdog.txt`.

**Retested 2026-12-18: both start and quit work.** With the patch installed, a
longer session (book open, page turns, settings, probe) ended normally:

```
[kindle] exit requested from the menu
[kindle] bye
CrossPoint exited normally
== cleanup
Wi-Fi radio restored (0)
== done
```

The watchdog did not fire — the app exited on its own — so the first exit
freeze remains unexplained rather than proven fixed. It may have been a
one-off stall on the loop-mounted `/mnt/us`. The cleanup trace shows all four
steps completing in two seconds, and the stock UI repainted. The first run's
log is kept as `crosspoint.log.old` on the device.

`crosspoint/probe.txt` from the same session has the facts needed for the
upstream model table: PaperWhite 4 / Moonshine / Rex (FBInk device id 870),
firmware 5.18.1, 1072x1448 at 300 dpi, stride 1088, 8 bpp, rotation 3,
Goodix touch on `/dev/input/event2` and the power key on `/dev/input/event0`.

**Build `ea8b0f5`, 2026-12-19: the exit hang is real.** Upstream's test build
([run 50311124535](https://github.com/chamnit/crosspoint-kindle/actions/runs/50311124535))
adds its own exit watchdog: 15 s after Exit it records the threads, kills
CrossPoint and restores the Kindle UI. It replaces our patch. A short session
(Settings screens only, as in the first frozen run) hung again:

- `crosspoint.log` ends at `[kindle] releasing the touchscreen`; no `bye`.
- The watchdog fired 15 s after Exit and the stock home screen was back
  3 s later, so the owner saw no freeze.
- The main thread was `R (running)` with `wchan=0`, and it survived SIGKILL:
  the framework's freeze detector reported it at 47–88 % CPU until a reboot
  three minutes later.
- Two later starts from KUAL did nothing: the launcher never ran again.

The watchdog report survived the reboot only through its `/dev/kmsg` copy, in
the stock syslog (`/proc/1/root/var/local/log/messages_*.gz` from Inkwell).
Reported in a
[#10 comment](https://github.com/chamnit/crosspoint-kindle/issues/10#issuecomment-7860658192);
details in [the 2026-12-19 journal](../journal/2026-12-19-crosspoint-exit-watchdog.md).

## Verso: the stock UI only

Verso 0.6.2 is the best reader tried from the stock UI: dictionaries,
highlights, good typography, and it launches like a book from the library.
On 2026-12-18 the device owner judged it **the best reading experience of all
the readers tried here**, including Inkwell's own Books. That is a judgement
about reading, not about convenience: Verso still needs the stock UI, while
Books is the one that starts under Inkwell and has the CSS work in this repo.

It cannot start under Inkwell. Its launcher (`/mnt/us/verso/verso.sh`) treats
the Amazon framework as part of itself: it pauses `awesome` and `pillow`,
stops the `statusbar` job, saves the visible framebuffer and restores it on
exit, and the reader waits on `lipc-wait-event com.lab126.powerd` for sleep and
wake. Its first check already fails outside the stock root:

```sh
POWER_STATE="$(lipc-get-prop com.lab126.powerd state 2>/dev/null)"
if [ "${POWER_STATE}" != "active" ]; then
    log "the Kindle isn't awake (power state: ${POWER_STATE}); not starting"
    exit 1
fi
```

`lipc-get-prop` is a stock-root binary and Inkwell's Alpine root has none, so
`POWER_STATE` comes back empty and the launcher reads that as "asleep" and
exits. Past that line it would pause and later restore an Amazon UI that is
not running, so the awake check is a symptom, not the only gap.

Asked upstream whether a replacement home screen is in scope, and offered the
launcher patch that skips the check when `lipc-get-prop` is missing:
[ShaderCompilation/Verso#102](https://github.com/ShaderCompilation/Verso/issues/102).

## Practical verdict

- For the best reading experience: **Verso**, started from the stock UI — the
  device owner's judgement on 2026-12-18. It has dictionaries, highlights and
  good typography, but Inkwell cannot launch it yet
  ([ShaderCompilation/Verso#102](https://github.com/ShaderCompilation/Verso/issues/102)).
- For reading inside Inkwell: **Books**, with prepared EPUBs and the CSS tweaks
  in [../docs/reading-experience.md](../docs/reading-experience.md). MuPDF
  here needs an explicit `@font-face`; Literata is now active.
- CrossPoint is installed as build `ea8b0f5`. It starts from the stock UI,
  but an exit can leave it running until a reboot, and it offers no advantage
  over Books or Verso for daily reading.
