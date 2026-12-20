# My Kindle

[![GitHub stars](https://img.shields.io/github/stars/jellydn/my-kindle)](https://github.com/jellydn/my-kindle/stargazers)

> My Kindle Paperwhite 4 setup with Inkwell (Alpine Linux instead of Amazon's UI): apps, readers, dashboard, experiments and lessons learned. #LearnInPublic

Inspired by [Learn in Public](https://learninpublic.org/), [my-ai-tools](https://github.com/jellydn/my-ai-tools) and [my-xteink](https://github.com/jellydn/my-xteink).

## Current setup

- Device: Kindle Paperwhite 4 (10th gen, 2018), 32 GB, i.MX6 SoloLite Lite.
- System: Inkwell 1.1.0 on Alpine Linux 3.24.2, kernel 4.1.15-lab126.
- Host: macOS, talking to the Kindle over Wi-Fi SSH and the USB network link.
- Preferred reader: Verso (stock UI) by the owner's judgement; Books is the Inkwell-native option.
- Library server: BookOrbit (Docker) on the Mac, serving `~/Books`.

## Knowledge base

| Topic           | Documentation                                                          |
| --------------- | ---------------------------------------------------------------------- |
| Getting started | [Device, boot model, SSH](docs/getting-started.md)                     |
| Jailbreak       | [How the device got here, and where to read up](docs/jailbreak.md)     |
| Apps            | [Launcher list and custom apps](docs/apps-and-launcher.md)             |
| Reading         | [Books, fonts and reading CSS](docs/reading-experience.md)             |
| Comics          | [CBZ, Panels mode and panel detection](docs/comics.md)                |
| Connectivity    | [USB, SSH and file transfer](docs/usb-and-ssh.md)                      |
| Library server  | [BookOrbit on the Mac](docs/bookorbit.md)                              |
| Apple Books     | [Syncing Apple Books in](docs/apple-books-sync.md)                     |
| Catalogue app   | [Browsing BookOrbit on the Kindle](docs/library-app.md)                |
| Dashboard       | [Weather, calendar, reading, to-do and AI usage](docs/dashboard.md)    |
| Battery         | [Why it drained overnight, and how to read the log](docs/battery.md)   |
| Experiments     | [Reader comparison](experiments/reader-comparison.md)                  |
| Resources       | [Links and upstream issues](resources/links.md)                        |
| Journal         | [First day — 2026-12-16](journal/2026-12-16-first-day.md) · [Catalogue and CrossPoint — 2026-12-17](journal/2026-12-17-catalogue-and-crosspoint.md) · [CrossPoint exit watchdog — 2026-12-19](journal/2026-12-19-crosspoint-exit-watchdog.md) |

## What is in this repo

<p>
  <img src="docs/images/home.png" alt="Inkwell home screen" width="300">
  <img src="docs/images/dashboard.png" alt="Dashboard with weather, calendar, AI usage, reading and to-do" width="560">
</p>

The home screen, and the Dashboard with weather, calendar, AI usage, reading
progress and the open to-do items.

Notes and small pieces of code from actually using the device: what worked, what
froze, and why. The custom pieces are kept here in full:

- `scripts/todo.c` - a Todo app for Inkwell's launcher, built against Inkwell's own UI headers.
- `scripts/dashboard-reading-stats.patch` - a patch for `dashboard-fetch` that shows the last book, progress and open todo items on the Dashboard.
- `scripts/dashboard-ai-usage.patch` - shows that section even without a server (`server = local`) and adds AI usage from CodexBar.
- `scripts/ai-usage-endpoint.py` - serves CodexBar's numbers to the Dashboard from the Mac.
- `scripts/install-fonts.sh` - installs the OFL reading faces into Inkwell's font folder.
- `scripts/set-reading-font.sh` - makes Books actually use Literata (MuPDF needs an explicit `@font-face`, it does not scan the font folder).
- `scripts/sync-apple-books.sh` - repacks DRM-free Apple Books (which Apple stores as unpacked EPUB folders) and copies them into BookOrbit and onto the Kindle.
- `scripts/library.c` - a Library app that lists the BookOrbit OPDS feed on the Kindle and downloads a book straight into Books.
- `configs/` - example launcher list and Dashboard configuration.

## Roadmap

- [x] Document the device, boot model and SSH access.
- [x] Customise the launcher, fonts and Books reading CSS.
- [x] Build a custom app with Inkwell's UI library.
- [x] Dashboard with weather, calendar, reading stats, to-do and AI usage.
- [x] Back up every book from the Kindle into BookOrbit.
- [x] Sync DRM-free Apple Books into BookOrbit and onto the Kindle.
- [x] Browse the BookOrbit catalogue on the device and download from it (Library app).
- [x] Try the stock reader apps (CrossPoint, KOReader, ShamsaInk, Verso, AnkINK); only Verso stays installed.
- [x] Overnight battery test. The SSH wake flag kept the Kindle up all night (1–1.8%/h); it now suspends after 2 hours (Inkwell #31), and a suspended night measured 0.55%/h.
- [ ] CrossPoint starts from the stock UI, but an exit can hang: on build ea8b0f5 the exit watchdog gives the UI back after 15 s, yet CrossPoint keeps running until a reboot (reported upstream as #10).
- [ ] Verso under Inkwell waits on upstream (ShaderCompilation/Verso#102).
- [ ] Landscape reading in Books waits on upstream (pragyaangaur/Inkwell#15).
- [ ] Send fixes upstream.

## Notes

Nothing here contains passwords, tokens, calendar addresses or Wi-Fi details.
Device findings are from one Paperwhite 4; other models may differ.

## License

MIT, see [LICENSE](LICENSE).
