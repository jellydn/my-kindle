# Installing an Inkwell PR build, and going back

The fixes made on this device went to Inkwell as PRs, and all of them are now
merged. To try a branch before it is released, install its apps over SSH with
`scripts/inkwell-build.sh`. It backs up what it replaces on the Kindle's
drive, and `restore` puts that back.

## Merged and released

The reading stack (#16 to #20) and CI (#21) were merged upstream together on
2026-12-18, and #24 a little later. Upstream then released them in two
editions:

- [v1.4.0](https://github.com/pragyaangaur/inkwell/releases/tag/v1.4.0),
  Common (PW3 and PW4): typography, dictionaries, highlights and notes.
- [v1.5.1](https://github.com/pragyaangaur/inkwell/releases/tag/v1.5.1),
  Paperwhite 4: all of the above, plus landscape, the refresh changes and the
  Wi-Fi fix from #24. This is the edition for this device.

Before the merge, #21's workflow built two prereleases on the fork,
[v1.4.0-stack.1](https://github.com/jellydn/inkwell/releases/tag/v1.4.0-stack.1)
and [v1.4.0-stack.2](https://github.com/jellydn/inkwell/releases/tag/v1.4.0-stack.2).

| PR                                                     | Issue                                                    | What                                             | Device test on the PW4 (2026-12-18)                                                         |
| ------------------------------------------------------ | -------------------------------------------------------- | ------------------------------------------------ | ------------------------------------------------------------------------------------------- |
| [#16](https://github.com/pragyaangaur/inkwell/pull/16) | [#8](https://github.com/pragyaangaur/inkwell/issues/8)   | Ghosting: count every refresh                    | Pass: full flash on app open, back home, clock tap, page-number tap and every 6th page      |
| [#17](https://github.com/pragyaangaur/inkwell/pull/17) | [#9](https://github.com/pragyaangaur/inkwell/issues/9)   | Text and display settings (Aa)                   | Pass: Literata from `/mnt/us/fonts` (variable font), Dark weight, 1.4 spacing; book reflows |
| [#18](https://github.com/pragyaangaur/inkwell/pull/18) | [#15](https://github.com/pragyaangaur/inkwell/issues/15) | Landscape reading                                | Pass so far: turned layout and taps; sleep and wake while turned not checked                |
| [#19](https://github.com/pragyaangaur/inkwell/pull/19) | [#12](https://github.com/pragyaangaur/inkwell/issues/12) | Dictionary lookup                                | Pass: WordNet download in about 10 s, hold on a word shows its entry                        |
| [#20](https://github.com/pragyaangaur/inkwell/pull/20) | [#13](https://github.com/pragyaangaur/inkwell/issues/13) | Highlights and notes                             | Pass: highlight, note, list, export, Go to after reflow (bug found and fixed)               |
| [#21](https://github.com/pragyaangaur/inkwell/pull/21) |                                                          | CI builds and releases with GitHub Actions       | Not needed: no code that runs on the Kindle                                                 |
| [#24](https://github.com/pragyaangaur/inkwell/pull/24) | [#23](https://github.com/pragyaangaur/inkwell/issues/23) | Wi-Fi comes back after a suspend (`wlan` script) | Pass: Wi-Fi and SSH back about 7 s after a wake, and after a reboot                         |

On the PW4, Wi-Fi stayed down after every sleep because Inkwell suspended with
the `bcmdhd` driver still loaded. #24 adds a `wlan` script that unloads the
driver before a suspend and loads it again after, as Amazon's firmware does.

The stack's PRs all targeted `main`, because GitHub cannot base a PR on a
branch that exists only in a fork. A comment on #16 asks upstream to turn on
stacked PRs, so later stacks show only their own commits.

## Merged on 2026-12-19

#25, #28, #29 and #31 are in [v1.6.0](https://github.com/pragyaangaur/inkwell/releases/tag/v1.6.0)
(common) and [v1.7.0](https://github.com/pragyaangaur/inkwell/releases/tag/v1.7.0)
(PW4 edition). #26 merged later the same day and is only in the beta builds so
far: [v1.8.0-beta.2](https://github.com/pragyaangaur/inkwell/releases/tag/v1.8.0-beta.2)
(common) and [v1.9.0-beta.2](https://github.com/pragyaangaur/inkwell/releases/tag/v1.9.0-beta.2)
(PW4 edition). #31, the 2-hour limit on keeping SSH awake, is described in
[battery.md](battery.md).

| PR                                                     | Issue                                                    | What                                                      | Device test on the PW4                                  |
| ------------------------------------------------------ | -------------------------------------------------------- | --------------------------------------------------------- | ------------------------------------------------------- |
| [#25](https://github.com/pragyaangaur/inkwell/pull/25) | [#14](https://github.com/pragyaangaur/inkwell/issues/14) | Library app for any OPDS server ([notes](library-app.md)) | Pass against BookOrbit: shelves, search, download, open |
| [#26](https://github.com/pragyaangaur/inkwell/pull/26) | [#6](https://github.com/pragyaangaur/inkwell/issues/6)   | Software update over Wi-Fi, with rollback                 | Pass: update, carry-over, manual rollback               |
| [#28](https://github.com/pragyaangaur/inkwell/pull/28) |                                                          | Home shows up to 20 apps                                  | Not yet (the PW4 runs a battery test)                   |
| [#29](https://github.com/pragyaangaur/inkwell/pull/29) | [#27](https://github.com/pragyaangaur/inkwell/issues/27) | `tap` finds the touch panel (`event2` on the PW4)         | Not yet                                                 |

**Software update (#26).** Settings → Software update checks GitHub for the
newest release of the running edition, downloads it, checks it against
`SHA256SUMS` and stages it. `boot.sh` installs it at the next restart, before
it mounts anything, and keeps the old image as `alpine.img.old`. A new image
that does not keep its home screen up for 20 s is rolled back at the next
boot. A manual rollback is in Settings and in a new **Inkwell: roll back**
library script. The update carries over the home app list (with Verso),
`/etc/dropbear` host keys, `/root` and the paths in `/etc/own/keep`. It
refuses every release up to 1.5.1, because those cannot roll back. So install
a beta with #26 over USB once; after that, Settings → Software update works,
and **Beta releases** on the same screen also offers prereleases.

**Home (#28).** Home read at most 16 apps. With Library the stock list is 16,
so an added entry such as Verso did not show, and a drag to reorder deleted
the hidden lines from `/etc/own/apps`. #28 shows 20 and keeps lines past the
limit.

**Tap (#29).** On the PW4, `event1` is the power chip and the touch panel is
`event2`, so `tap x y` over SSH did nothing. #29 opens the first node with
touch axes, as the apps do.

## Build a branch

The build needs the cross toolchain from Inkwell's README (`tools/fetch.sh`,
then `brew install llvm lld cmake ninja e2fsprogs` on a Mac):

```sh
git clone https://github.com/jellydn/inkwell ~/src/inkwell
cd ~/src/inkwell
git switch feat/ota-update   # or the branch of the PR you want
./build-ui.sh                # the apps go to out/
```

## Install it

Go back to the home screen first. A running app keeps its old code until it
starts again, and home keeps it until the next boot.

```sh
KINDLE_HOST=<kindle> scripts/inkwell-build.sh install ~/src/inkwell
```

The script copies the apps in `out/` to `/usr/local/bin` and Inkwell's
`render.js` to `/usr/local/share/inkwell/`. Before that, it copies the files
they replace and the reading state (`linux/reader`) to
`linux/backup-pre-<branch>-<commit>` on the Kindle's drive. It stops if that
folder already exists, so a second install cannot overwrite the first backup.

A release zip works the same way. The script reads the apps out of the zip's
`linux/alpine.img` with `debugfs`:

```sh
KINDLE_HOST=<kindle> scripts/inkwell-build.sh install ~/Downloads/Inkwell-1.5.1.zip
```

Only the apps and `render.js` change. `boot.sh`, `own-init` and the other
scripts in the Alpine image stay as they are. A change there needs a full
image install, the upstream way: #24, for example, is mostly the new `wlan`
script and `own-init`, so installing its apps alone does not fix Wi-Fi.

SSH uses your key on port 2022 (Wi-Fi). Set `SSHPASS` to log in with the
device password, or `KINDLE_HOST=192.168.15.244 KINDLE_PORT=2222` for USB.
Which port answers over Wi-Fi changed between tests (2022 one day, 2222
another), so try `KINDLE_PORT=2222` when 2022 refuses.

## Go back

```sh
KINDLE_HOST=<kindle> scripts/inkwell-build.sh list
KINDLE_HOST=<kindle> scripts/inkwell-build.sh restore feat-highlights-64d0b49
```

`restore` puts back the apps and `render.js` from the backup. It does not
touch the reading state, because the new build may have written to it since.
To put that back too:

```sh
ssh -p 2022 root@<kindle> 'cp -p /mnt/us/linux/backup-pre-<label>/reader/* /mnt/us/linux/reader/'
```

An app that was new in the build, and not on the Kindle before, stays after a
restore. It is harmless: nothing on the home screen starts it.

The hand installs on 2026-12-18 left backup folders such as `backup-pre-pr18`
that the script did not make. `restore` refuses any folder without `bin/` and
`render.js`; copy the files of such a folder back by hand.

## Things learned while testing

- Do not put the Kindle to sleep over SSH. Sleep turns off Wi-Fi, SSH cannot
  send the wake press, and someone must press the power button.
- After that wake, the key was no longer accepted on 2022 or 2222. Adding the
  `.pub` key to `linux/authorized_keys` again fixed it (see
  [usb-and-ssh.md](usb-and-ssh.md)).
- Settings that a PR adds, such as the Aa page, live in `linux/reader`. Back
  that folder up before a test that changes them.
