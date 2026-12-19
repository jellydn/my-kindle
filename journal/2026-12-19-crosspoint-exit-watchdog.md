# 2026-12-19 — CrossPoint's exit watchdog, tested

## The build

Upstream answered issue #10 with a test build
([run 50311124535](https://github.com/chamnit/crosspoint-kindle/actions/runs/50311124535),
commit `ea8b0f5`, still labelled 0.3.2). Its launcher adds an exit watchdog:
on Exit, CrossPoint writes to a FIFO; if it is still running 15 s later
(`CPK_EXIT_TIMEOUT`), the launcher records its threads in
`/tmp/crosspoint-exit-watchdog.txt` and the kernel log, kills it and gives the
Kindle UI back. It replaces our own `scripts/crosspoint-exit-watchdog.patch`.

Installed over SSH from Inkwell by copying `extensions/crosspoint` over the
old folder. The old extension, `crosspoint/`, `.crosspoint/` and the two
Library scriptlets are in
`~/Backups/kindle-apps/2026-12-19/crosspoint-before-ea8b0f5.tar.gz`.
`crosspoint.conf` sets nothing, so all defaults apply.

## The test: the UI comes back, CrossPoint does not quit

One session from KUAL in the stock UI: Settings screens, no book, then Exit.
To the eye, nothing froze. The logs tell more:

- `crosspoint.log` ends at `[kindle] releasing the touchscreen`, 29 s after
  start. No `bye`, no exit status, and no `== cleanup` from the launcher.
- The watchdog fired at 12:05:48, 15 s after Exit. The stock home screen was
  back by 12:05:51, so no power-button reset was needed.
- The watchdog report: main thread 8280 in state `R (running)`, `wchan=0`;
  a second thread asleep on a futex; `/mnt/us` mounted as `fuse.fsp` over
  the loop-mounted vfat. No kernel stacks: this kernel has no
  `/proc/<pid>/stack`.
- SIGKILL did not end it. The framework's freeze detector kept reporting
  pid 8280 at 47–88 % CPU until the reboot about three minutes later.
- The second and third starts from KUAL did nothing. The launcher never
  rotated `crosspoint.log`, and the syslog has no new CrossPoint lines.
  The logs cannot say whether the stuck process or a stalled write to
  `/mnt/us` blocked it.

The probe was not run, so `probe.txt` is still the 12-18 one.

So the earlier "one-off" exit freeze is real and reproduces in a short
Settings-only session, as it did the first time. The watchdog hides it from
the user but cannot end the process; only a reboot does.

## Where the evidence was

`/tmp` does not survive the reboot back to Inkwell, so
`/tmp/crosspoint-exit-watchdog.txt` was gone. The copy the watchdog writes to
`/dev/kmsg` was not: the stock system's syslog keeps compressed files in
`/var/local/log/messages_*.gz`, reachable from Inkwell as
`/proc/1/root/var/local/log`. `zcat` and `grep crosspoint` found the whole
report.

Worth keeping for every stock-UI test from now on: anything a stock-UI app
writes to `/dev/kmsg` is still readable from Inkwell after the reboot.

## Reported

[#10 comment](https://github.com/chamnit/crosspoint-kindle/issues/10#issuecomment-7860658192),
with the logs in a
[gist](https://gist.github.com/jellydn/fff8e85dad495c087f662722ad9bfaa0).
Book titles in the logs are replaced with `<book>`; the serial prefix
(`G000T6`, the model code) is kept.

The new build stays installed. It does not leave the screen frozen, but after
one exit CrossPoint cannot start again until the Kindle reboots.

## Still open

- Upstream's answer on the thread that keeps running after SIGKILL.
- The overnight battery test with suspend enabled, starting 21:30 tonight.
