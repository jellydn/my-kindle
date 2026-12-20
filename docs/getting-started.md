# Getting started

## The device

| Component      | Details                                                     |
| -------------- | ----------------------------------------------------------- |
| Device         | Kindle Paperwhite 4 (10th gen, 2018), 32 GB                 |
| SoC            | i.MX6 SoloLite Lite (i.MX6SLL, Cortex-A9, 1 core)           |
| Screen         | 1072 × 1448 e-ink, 300 ppi, front light                     |
| RAM            | 512 MB (491 MB visible, about 40 MB used by Inkwell itself) |
| Kernel         | 4.1.15-lab126 (Amazon's)                                    |
| System         | Inkwell 1.1.0 on Alpine Linux 3.24.2                        |
| Stock firmware | [5.18.1, jailbroken with AdBreak](jailbreak.md)              |

## How Inkwell boots

Amazon's bootloader and kernel still start the device. Then upstart runs
Amazon's hardware jobs (filesystems, kernel modules, display, touch, battery),
and everything in Amazon's userspace waits for dbus. Inkwell adds one upstart
job, `/etc/upstart/ownlinux.conf`, that starts on `starting dbus` as a task:
dbus stays at "starting", so Amazon's UI never starts. The job loop-mounts
`alpine.img` from the userstore, switches USB to a network link, and runs
`own-init` inside the Alpine system.

- The userstore (`/mnt/us`, the drive you see on a computer) holds
  `alpine.img`, `boot.sh`, `timezone`, `authorized_keys`, the books and apps.
- Leaving Inkwell always goes through a reboot.
- Crash guard: if the home screen crashes five times in a row, the next boot
  is the stock Kindle UI. Its exit codes are 10 = stock UI once,
  11 = reboot, 12 = power off, 13 = next boot stock. Do not kill the home
  screen over SSH.

## SSH

Two servers, both dropbear:

| Link  | Address                  | Port     | Login                                |
| ----- | ------------------------ | -------- | ------------------------------------ |
| Wi-Fi | the Kindle's LAN address | 2022     | password (set in the SSH app) or key |
| USB   | 192.168.15.244           | 22, 2222 | key only                             |

See [usb-and-ssh.md](usb-and-ssh.md) for setting up the USB link and keys.

## Timezone

Inkwell starts in UTC. `own-init` copies `/mnt/us/linux/timezone` to
`/etc/localtime` at every boot, so the persistent setting is one line in that
file:

```sh
# on the Kindle
printf 'Asia/Singapore\n' > /mnt/us/linux/timezone
cp /usr/share/zoneinfo/Asia/Singapore /etc/localtime
echo Asia/Singapore > /etc/timezone
date   # -> +08
```

The Dashboard and home screen show the local time after that.

## Sleep and the battery

A suspended PW4 loses about 0.55% an hour. With the SSH app's "Keep on while
asleep" toggle on, the CPU and Wi-Fi keep running behind the sleep screen for
2 hours first, at about 1% an hour; before Inkwell #31 that lasted all night.
See [battery.md](battery.md). Any app here sleeps after 15 minutes idle by writing
`mem` to `/sys/power/state`; the power button wakes it.

## Where things live

| Path                                         | What                                                                 |
| -------------------------------------------- | -------------------------------------------------------------------- |
| `/mnt/us/linux/`                             | boot files, timezone, dashboard.conf, reader state, models           |
| `/mnt/us/documents/`                         | books, the app scriptlets                                            |
| `/mnt/us/notes`, `sketches`, `todo`, `chess` | app data, readable from a computer                                   |
| `/etc/own/apps`                              | the launcher list (see [apps-and-launcher.md](apps-and-launcher.md)) |
| `/usr/local/bin/`                            | Inkwell's apps and the custom ones                                   |
| `/usr/local/share/inkwell/`                  | assets (`render.js`, the books renderer)                             |
