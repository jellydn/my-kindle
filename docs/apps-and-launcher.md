# Apps and the launcher

## The launcher list

The home screen reads `/etc/own/apps`, one app per line:

```
Label|icon|command
```

- Icons: `quill book skull globe page pencil wifi cube crown gear drop terminal knight paper key calendar`.
- The command is run through `sh -c`, so it can have arguments.

Current list (games removed on purpose, Chess kept):

```
Browser|globe|/usr/local/bin/browser
Sketch|pencil|/usr/local/bin/sketch
Notes|page|/usr/local/bin/notes
Books|book|/usr/local/bin/books
Library|cube|/usr/local/bin/library
Todo|page|/usr/local/bin/todo
Continue|book|/usr/local/bin/continue-reading
Dashboard|calendar|/usr/local/bin/dashboard
SSH|key|/usr/local/bin/sshapp
arXiv|paper|/usr/local/bin/arxiv
Terminal|terminal|/usr/local/bin/term
Chess|knight|/usr/local/bin/chess
Wi-Fi|wifi|/usr/local/bin/wifi
Settings|gear|/usr/local/bin/settings
```

Always back it up first (`cp /etc/own/apps /root/apps.bak`), and the home
screen must redraw or restart to pick up a change.

## Games

The stock Inkwell image ships four games and we removed three:

| Game                     | Binary                                                    | Kept?   |
| ------------------------ | --------------------------------------------------------- | ------- |
| Minecraft (rd-132211)    | `/usr/local/games/rd-kindle`                              | removed |
| TriKing (falling blocks) | `/usr/local/games/triking`                                | removed |
| Doom (shareware)         | `/usr/local/bin/doom` + `/usr/local/share/doom/doom1.wad` | removed |
| Chess                    | `/usr/local/bin/chess`                                    | kept    |

Removal was a launcher-line delete plus moving the binaries into a quarantine
folder (`/root/removed-games-…`) on the Kindle, so it stayed reversible.

## Two custom apps

Both are small shell or C programs in this repo.

### Todo (`scripts/todo.c`)

A checklist app written against Inkwell's own UI headers (`ui.h`: e-ink
drawing, widgets, on-screen keyboard) and cross-compiled with Inkwell's
`tools/kcc` (clang + lld + the Alpine armv7 sysroot):

- tap an item to tick it off, tap its × to delete;
- `+ New item` opens the on-screen keyboard;
- `Clear done` removes finished items;
- saved atomically after every change to `/mnt/us/todo/todo.txt`, as
  `0<TAB>text` / `1<TAB>text` lines, so it can also be edited from a computer.

Build (from an Inkwell source clone):

```sh
tools/fetch.sh          # downloads the sysroot (and more)
tools/kcc -Ithird_party/stb -Wno-unused-function -s \
    -fstack-protector-strong -o out/todo src/ui/todo.c
```

The binary goes into the Alpine image (`/usr/local/bin/`), because `/mnt/us`
is mounted `noexec` under Inkwell.

### Continue (`/usr/local/bin/continue-reading`)

Opens the most recently read book directly in Books. Books accepts a file
path as its first argument, and each book's state file in
`/mnt/us/linux/reader/` records its path:

```sh
#!/bin/sh
R=/mnt/us/linux/reader
f=$(ls -t "$R"/*.txt 2>/dev/null | head -n 1)
[ -n "$f" ] || exit 0
p=$(sed -n 's/^path //p' "$f" | head -n 1)
[ -n "$p" ] || exit 0
exec /usr/local/bin/books "$p"
```

### Library (`scripts/library.c`)

Browses the BookOrbit catalogue over OPDS, downloads a book into
`/mnt/us/documents` and opens it in Books. Config in
`/mnt/us/linux/library.conf`; `library --check` prints the feed count over
SSH without touching the screen. Details:
[../docs/library-app.md](../docs/library-app.md).

## Launcher wrappers for stock-UI apps

Apps written for Amazon's UI (KOReader, Verso, ShamsaInk, CrossPoint) can be
started from Inkwell with a small wrapper, but they are written for the stock
framework, so two things are needed:

1. `/mnt/us` is `noexec` under Inkwell: `mount -o remount,exec /mnt/us` first
   (lasts until reboot).
2. Some need the stock system's glibc, reached with Inkwell's `kindle`
   wrapper (`chroot /proc/1/root ...`).

Example wrapper:

```sh
#!/bin/sh
mount -o remount,exec /mnt/us 2>/dev/null
cd /mnt/us/APP || exit 1
exec ./launch.sh
```

Results of those trials are in
[../experiments/reader-comparison.md](../experiments/reader-comparison.md).

A wrapper is not enough for **Verso**: its launcher checks
`lipc-get-prop com.lab126.powerd state` first, and that binary does not exist
in the Alpine root, so it exits as if the Kindle were asleep (even through the
`kindle` chroot it pauses and restores an Amazon UI that is not running under
Inkwell). Question filed upstream:
[ShaderCompilation/Verso#102](https://github.com/ShaderCompilation/Verso/issues/102).
