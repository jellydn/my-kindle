# Battery drain

Overnight drain is fixed: with "Keep on while asleep" on, the Kindle now
stays reachable for 2 hours on the sleep screen and then suspends. Measured
on 2026-12-19/20, it lost about 1%/h for those 2 hours and 0.55%/h while
suspended, against 1.0 to 1.8%/h all night before the fix.

The fix is [Inkwell PR #31](https://github.com/pragyaangaur/inkwell/pull/31),
merged upstream on 2026-12-19. The rest of this page covers the cause, the
measurements, and how to read the log.

## The cause: one file

`/mnt/us/linux/ssh-wifi.awake` is the "Keep on while asleep" toggle in the
SSH app. In `sleep.h`, every app sleeps on the same idle hook: draw the sleep
screen, blank the frontlight, write `mem` to `/sys/power/state`, restore on
wake. `stay_awake()` skipped the suspend when both Wi-Fi flags existed,
because a suspended Kindle cannot answer SSH. So the screen looked asleep all
night while the CPU, Wi-Fi and RAM kept running, until someone pressed the
power button.

| File                   | Meaning                                                    |
| ---------------------- | ---------------------------------------------------------- |
| `linux/ssh-wifi`       | the SSH server over Wi-Fi is enabled                       |
| `linux/ssh-wifi.awake` | keep SSH up for 2 hours after the Kindle goes to sleep     |

Since PR #31 the flag lasts 2 hours per sleep (`AWAKE_SECS` in `sleep.h`).
The flag stays set, so every later sleep keeps SSH up for 2 hours again.
With PR #24 in the same image, Wi-Fi and SSH come back after the power
button wakes the Kindle; on an older image they stay down until a reboot.

To skip the 2 hours, turn "Keep on while asleep" off in the SSH app, or:

```sh
rm /mnt/us/linux/ssh-wifi.awake     # over USB, or over SSH
```

## The measurements

All on the PW4, unplugged, from `linux/battery.log`:

| Night                     | Awake flag | Build                   | Battery | Rate                                  |
| ------------------------- | ---------- | ----------------------- | ------- | ------------------------------------- |
| 12-16 23:59 → 12-17 09:30 | on         | before the fix          | 97→80%  | 1.79%/h, never suspended              |
| 12-17 22:01 → 12-18 07:51 | on         | before the fix          | 80→70%  | 1.02%/h, never suspended              |
| 12-18 23:48 → 12-19 07:05 | off        | before the fix          | 88→83%  | ≤0.69%/h, suspended (only 2 samples)  |
| 12-19 22:01 → 12-20 09:05 | on         | OTA image with #24, #31 | 52→46%  | ~1%/h for 2 h, then 0.55%/h suspended |

The last night's log, with the new lines:

```
12-19 22:05  52 Discharging   sleep screen since about 22:01, SSH up
12-19 23:55  50 Discharging
12-20 00:01  51 Suspend       2 hours after the sleep screen
12-20 09:05  46 Resume        power button
```

`own.log` shows `wlan down` before the suspend and `wlan up` with a new DHCP
lease after the wake, and SSH answered without a reboot.

The "6%/h" stretches in the first notes were daytime development sessions
(several reboots and installs an hour), not overnight drain. The gauge moves
by 1 to 4% around a reboot, so read rates over hours, not single samples.

## Reading the numbers

`/mnt/us/linux/battery.log` has a sample every ten minutes, written by
`own-init`, and a line as the Kindle suspends and as it wakes, written by
the sleep code. The Settings app graphs it:

```
<epoch> <percent> <Discharging|Charging|Full|Suspend|Resume>
```

The ten-minute samples stop while the Kindle is suspended, so the drain while
suspended is the difference between a `Suspend` line and the next `Resume`
line. The two always come as a pair; a pair in the same second means the
kernel refused the suspend (for example with the USB cable in). The log keeps
about a week (1000 lines). The suspended rate of each night:

```sh
python3 - <<'PY'
rows = [line.split() for line in open('/mnt/us/linux/battery.log')]
for (t0, p0, s0), (t1, p1, s1) in zip(rows, rows[1:]):
    if s0 == 'Suspend' and s1 == 'Resume' and int(t1) > int(t0):
        h = (int(t1) - int(t0)) / 3600
        print("%.1f h suspended, %.2f%%/h" % (h, (int(p0) - int(p1)) / h))
PY
```

## What still costs power when awake

- Frontlight. `linux/light` holds the level the apps restore after sleep; it
  is the biggest single drain while reading and is off while asleep.
- Wi-Fi. The PW4's driver is unloaded before each suspend and loaded again
  after it (`wlan down` and `wlan up`).
- The Dashboard refreshes every `refresh_minutes` (15 here), each time
  running `dashboard-fetch`. That is a few seconds of CPU every quarter hour,
  and only while awake.
- Amazon's boot pins the CPU at full speed; `own-init` switches it to
  `ondemand` 20 seconds after the home screen stays up.

## If it drains again

Look for `Suspend` and `Resume` lines first. If a night has ten-minute
samples all through and no `Suspend` line, the Kindle never suspended: an app
outside Inkwell's sleep code (Verso, KOReader, CrossPoint, an app started over
SSH) may hold the screen, or the sleep code is from before PR #31. If the
lines are there and the suspended rate is well above 0.5%/h, check that
`cat /sys/power/state` lists `mem`.
