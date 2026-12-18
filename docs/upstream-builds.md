# Installing an Inkwell PR build, and going back

The fixes made on this device are open PRs on Inkwell. To run one before it
is merged, install its apps over SSH with `scripts/inkwell-build.sh`. It backs
up what it replaces on the Kindle's drive, and `restore` puts that back.

## The open PRs

They are stacked: each branch is built on the one above it, so the last one
has all five. Each PR targets `main`, because GitHub cannot base a PR on a
branch that exists only in a fork; review only each PR's own commits.

| PR                                                     | Branch                   | Issue                                                    | Device test on the PW4 (2026-12-18)                                                         |
| ------------------------------------------------------ | ------------------------ | -------------------------------------------------------- | ------------------------------------------------------------------------------------------- |
| [#16](https://github.com/pragyaangaur/inkwell/pull/16) | `fix/eink-ghosting`      | [#8](https://github.com/pragyaangaur/inkwell/issues/8)   | Pass: full flash on app open, back home, clock tap, page-number tap and every 6th page      |
| [#17](https://github.com/pragyaangaur/inkwell/pull/17) | `feat/epub-typography`   | [#9](https://github.com/pragyaangaur/inkwell/issues/9)   | Pass: Literata from `/mnt/us/fonts` (variable font), Dark weight, 1.4 spacing; book reflows |
| [#18](https://github.com/pragyaangaur/inkwell/pull/18) | `feat/landscape-reading` | [#15](https://github.com/pragyaangaur/inkwell/issues/15) | Pass so far: turned layout and taps; sleep and wake while turned not checked                |
| [#19](https://github.com/pragyaangaur/inkwell/pull/19) | `feat/dictionary-lookup` | [#12](https://github.com/pragyaangaur/inkwell/issues/12) | Pass: WordNet download in about 10 s, hold on a word shows its entry                        |
| [#20](https://github.com/pragyaangaur/inkwell/pull/20) | `feat/highlights`        | [#13](https://github.com/pragyaangaur/inkwell/issues/13) | Pass: highlight, note, list, export, Go to after reflow (bug found and fixed)               |

The branches are on [jellydn/inkwell](https://github.com/jellydn/inkwell).

## Build a branch

The build needs the cross toolchain from Inkwell's README (`tools/fetch.sh`,
then `brew install llvm lld cmake ninja e2fsprogs` on a Mac):

```sh
git clone https://github.com/jellydn/inkwell ~/src/inkwell
cd ~/src/inkwell
git switch feat/highlights   # the top of the stack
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
KINDLE_HOST=<kindle> scripts/inkwell-build.sh install ~/Downloads/Inkwell-1.3.0.zip
```

Only the apps and `render.js` change. `boot.sh` and the rest of the Alpine
image stay as they are; for those, install the release the upstream way.

SSH uses your key on port 2022 (Wi-Fi). Set `SSHPASS` to log in with the
device password, or `KINDLE_HOST=192.168.15.244 KINDLE_PORT=2222` for USB.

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
