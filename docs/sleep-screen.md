# Choosing a sleep screen

Inkwell already has a sleep-screen picker, so there is no need to change the
built-in night sky: **Settings → Sleep screen** offers:

- **Night sky** — the default, drawn by the Kindle itself.
- **Dashboard** — the Dashboard page with the weekday instead of the clock.
- **Your script** — `/mnt/us/linux/sleep.sh`, which can draw anything.

Picking one previews it for a few seconds before returning to Settings. The
choice is saved in `/mnt/us/linux/sleep.conf` as `sleep_screen =` and
`refresh_minutes =`, so it stays across updates.

## Showing your own pictures

Inkwell ships a slideshow example that advances one picture each time the
Kindle goes to sleep. It is also kept here as
[scripts/sleep-slideshow.sh](../scripts/sleep-slideshow.sh) in case the release
examples are not on the drive:

```sh
cp scripts/sleep-slideshow.sh /Volumes/Kindle/linux/sleep.sh   # over USB
mkdir -p /Volumes/Kindle/pictures
cp your-images/*.png /Volumes/Kindle/pictures/
```

Put PNG, JPEG or PGM files in `/mnt/us/pictures`; **1072×1448** fills the PW4
screen. Then pick **Your script** in Settings → Sleep screen. It needs no Wi-Fi:
`show-picture` scales the image to fit, and `sleep-slideshow.next` remembers
which one comes next.

On the PW4, **Update while asleep** (Off, 15, 30, 60 or 180 minutes) wakes the
Kindle on its RTC alarm to run the sleep screen again, so the slideshow advances
while the device sleeps. Each wake costs a little battery; see
[battery.md](battery.md) for how the log shows it.

## More named choices

The picker reads `/etc/own/sleep-screens` inside Inkwell's root, one
`Label|sleep_screen` line per choice, up to six:

```text
Night sky|night
Dashboard|dashboard
My pictures|/mnt/us/linux/sleep.sh
```

Edit that file over SSH on an Inkwell boot. An OTA update can replace it; add
`/etc/own/sleep-screens` to `/etc/own/keep` if you want to preserve your labels.

## Writing your own sleep screen

`sleep_screen =` is the full path of a program or script, or the name of one in
`/usr/local/bin` (such as `dashboard`). Inkwell runs it as **root** with full
privileges, calling it with `sleep` when the Kindle sleeps and, when "Update
while asleep" is on, with `wake` on each alarm. It has up to 90 seconds and
should exit 0 once something is on the panel; otherwise the night sky is drawn.
`show-picture <file>` puts a PNG, JPEG or PGM on screen, and `wait-online`
waits for Wi-Fi after a wake. Only run scripts you trust.
