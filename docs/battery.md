# Battery drain

The device logged 0.68%/h over 42 hours, with long stretches of 6%/h: 29%
lost between 2026-12-16 14:54 and 2026-12-18 09:41, including 30% overnight.
A suspended Kindle should lose a percent or two a day, not six an hour, so it
was not sleeping.

## The cause: one file

`/mnt/us/linux/ssh-wifi.awake` was written on 2026-12-16 at 15:00, and the
fast drain starts in the next sample (15:02). It is the "Keep on while
asleep" toggle in the SSH app, and it does exactly what its subtitle says:
_"It only looks asleep, and uses more battery."_

In `sleep.h`, every app sleeps on the same idle hook: draw the sleep screen,
blank the frontlight, write `mem` to `/sys/power/state`, restore on wake.
`stay_awake()` skips the suspend when both Wi-Fi flags exist, because a
suspended Kindle cannot answer SSH. So the screen looked asleep all night
while the CPU, Wi-Fi and RAM kept running.

| File                   | Meaning                                                       |
| ---------------------- | ------------------------------------------------------------- |
| `linux/ssh-wifi`       | the SSH server over Wi-Fi is enabled                          |
| `linux/ssh-wifi.awake` | keep the Kindle awake so it answers SSH while it looks asleep |

Fix: turn "Keep on while asleep" off in the SSH app, or remove the file:

```sh
rm /mnt/us/linux/ssh-wifi.awake     # over USB, or over SSH
```

SSH still works; the Kindle now suspends after 15 minutes idle
(`IDLE_SECS` in `eink.h`) and drops off the network until the power button
wakes it. That is the trade: reachable at any time, or a battery that lasts.

## Reading the numbers

`/mnt/us/linux/battery.log` has a sample every ten minutes, written by
`own-init`, and the Settings app graphs it:

```
<epoch> <percent> <Discharging|Charging>
```

The log keeps about a week (1000 lines). A quick rate:

```sh
python3 - <<'PY'
rows = [(int(a), int(b)) for a, b, _ in
        (line.split() for line in open('/mnt/us/linux/battery.log'))]
print("%.2f%%/h over %.1f h" %
      ((rows[0][1] - rows[-1][1]) / ((rows[-1][0] - rows[0][0]) / 3600),
       (rows[-1][0] - rows[0][0]) / 3600))
PY
```

## What still costs power when awake

- Frontlight. `linux/light` holds the level the apps restore after sleep; the
  session above ran at 1253, high for indoor reading. It is the biggest
  single drain while reading and near zero while asleep.
- Wi-Fi. Fine to leave on now that suspend works; the radio idles with the
  system. CrossPoint and the SSH app both switch it off when they have no use
  for it.
- The Dashboard refreshes every `refresh_minutes` (15 here), each time
  running `dashboard-fetch`. That is a few seconds of CPU every quarter hour.
- Amazon's boot pins the CPU at full speed; `own-init` switches it to
  `ondemand` 20 seconds after the home screen stays up.

## If it drains again

Check the two flags first, then the rate in the log. If both flags are absent
and the drain is still several percent an hour, the device is not suspending:
`cat /sys/power/state` should list `mem`, and `echo mem > /sys/power/state`
as root should put it to sleep at once (the cable can refuse the request,
which is why the code falls back to waiting for the power button).
