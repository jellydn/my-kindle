# My Kindle

[![GitHub stars](https://img.shields.io/github/stars/jellydn/my-kindle)](https://github.com/jellydn/my-kindle/stargazers)

> My Kindle Paperwhite 4 setup with Inkwell (Alpine Linux instead of Amazon's UI): apps, readers, dashboard, experiments and lessons learned. #LearnInPublic

Inspired by [Learn in Public](https://learninpublic.org/), [my-ai-tools](https://github.com/jellydn/my-ai-tools) and [my-xteink](https://github.com/jellydn/my-xteink).

## Current setup

- Device: Kindle Paperwhite 4 (10th gen, 2018), 32 GB, i.MX6 SoloLite Lite.
- System: Inkwell 1.1.0 on Alpine Linux 3.24.2, kernel 4.1.15-lab126.
- Host: macOS, talking to the Kindle over Wi-Fi SSH and the USB network link.
- Preferred reader: Verso, by the owner's judgement, now started from the Inkwell home screen; Books is the Inkwell-native option.
- Library server: BookOrbit (Docker) on the Mac, serving `~/Books`.
- Upstream: fixes from this device are merged through Inkwell v1.7.0 (PW4 edition); details in [docs/upstream-builds.md](docs/upstream-builds.md). Xteink X4C research lives in [my-xteink](https://github.com/jellydn/my-xteink).

## Knowledge base

| Topic           | Documentation                                                          |
| --------------- | ---------------------------------------------------------------------- |
| Getting started | [Device, boot model, SSH](docs/getting-started.md)                     |
| Jailbreak       | [How the device got here, and where to read up](docs/jailbreak.md)     |
| Apps            | [Launcher list and custom apps](docs/apps-and-launcher.md)             |
| Reading         | [Books, fonts and reading CSS](docs/reading-experience.md)             |
| Sleep screen    | [Choosing a sleep screen or picture slideshow](docs/sleep-screen.md)   |
| Comics          | [CBZ, Panels mode and panel detection](docs/comics.md)                |
| E-ink refresh   | [Why ghosting built up, and the fix](docs/eink-refresh.md)             |
| Upstream builds | [Install an Inkwell PR build, and go back](docs/upstream-builds.md)    |
| Connectivity    | [USB, SSH and file transfer](docs/usb-and-ssh.md)                      |
| Library server  | [BookOrbit on the Mac](docs/bookorbit.md)                              |
| Apple Books     | [Syncing Apple Books in](docs/apple-books-sync.md)                     |
| Catalogue app   | [Browsing BookOrbit on the Kindle](docs/library-app.md)                |
| Dashboard       | [Weather, calendar, reading, to-do and AI usage](docs/dashboard.md)    |
| Battery         | [Why it drained overnight, and how to read the log](docs/battery.md)   |
| Experiments     | [Reader comparison](experiments/reader-comparison.md)                  |
| Resources       | [Links and upstream issues](resources/links.md)                        |
| Journal         | [First day — 2026-12-16](journal/2026-12-16-first-day.md) · [Catalogue and CrossPoint — 2026-12-17](journal/2026-12-17-catalogue-and-crosspoint.md) · [Upstream stack — 2026-12-18](journal/2026-12-18-upstream-stack.md) · [Merged, and Verso at home — 2026-12-19](journal/2026-12-19-merged-and-verso.md) · [CrossPoint exit watchdog — 2026-12-19](journal/2026-12-19-crosspoint-exit-watchdog.md) |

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
- `scripts/set-reading-font.sh` - makes Books actually use Literata (MuPDF needs an explicit `@font-face`, it does not scan the font folder). Only needed without [Inkwell#17](https://github.com/pragyaangaur/inkwell/pull/17), which adds a font setting.
- `scripts/inkwell-build.sh` - installs the apps of an Inkwell branch build or release over SSH, with a backup on the Kindle that `restore` puts back.
- `scripts/sync-apple-books.sh` - repacks DRM-free Apple Books (which Apple stores as unpacked EPUB folders) and copies them into BookOrbit and onto the Kindle.
- `scripts/library.c` - a Library app that lists the BookOrbit OPDS feed on the Kindle and downloads a book straight into Books.
- `configs/` - example launcher list and Dashboard configuration.

## Milestones (all complete)

Everything on the original roadmap is done. Upstream follow-ups are tracked in
[docs/upstream-builds.md](docs/upstream-builds.md) and
[resources/links.md](resources/links.md).

- [x] Document the device, boot model and SSH access.
- [x] Customise the launcher, fonts and Books reading CSS.
- [x] Build a custom app with Inkwell's UI library.
- [x] Dashboard with weather, calendar, reading stats, to-do and AI usage.
- [x] Back up every book from the Kindle into BookOrbit.
- [x] Sync DRM-free Apple Books into BookOrbit and onto the Kindle.
- [x] Browse the BookOrbit catalogue on the device and download from it (Library app).
- [x] Try the stock reader apps (CrossPoint, KOReader, ShamsaInk, Verso, AnkINK). KOReader and ShamsaInk were removed; Verso is the daily reader and CrossPoint build `ea8b0f5` is kept for the exit-watchdog test.
- [x] Overnight battery test. The SSH wake flag kept the Kindle up all night (1–1.8%/h); it now suspends after 2 hours (Inkwell #31), and a suspended night measured 0.55%/h.
- [x] CrossPoint from the stock UI: the exit watchdog gives the Kindle UI back after 15 s; the app-side hang is still reported upstream as [chamnit/crosspoint-kindle#10](https://github.com/chamnit/crosspoint-kindle/issues/10). No longer blocks this setup.
- [x] Verso runs under Inkwell from a home entry, with a powerd-free Kindle mode (draft [ShaderCompilation/Verso#118](https://github.com/ShaderCompilation/Verso/pull/118), findings on [#102](https://github.com/ShaderCompilation/Verso/issues/102)); used daily. A port to the Xteink X4C is not feasible.
- [x] Landscape reading in Books: [#18](https://github.com/pragyaangaur/inkwell/pull/18) for [#15](https://github.com/pragyaangaur/inkwell/issues/15) merged and shipped in v1.5.1 (PW4 edition). Residual edge-case checks are noted in [docs/reading-experience.md](docs/reading-experience.md).
- [x] Send fixes upstream ([device results](docs/upstream-builds.md#merged-and-released)).
  - [x] Ghosting, text settings, dictionary, highlights and CI: [#16](https://github.com/pragyaangaur/inkwell/pull/16) to [#21](https://github.com/pragyaangaur/inkwell/pull/21), merged and released in v1.4.0 (common) and v1.5.x (PW4).
  - [x] Wi-Fi back after a suspend on the PW4: [#24](https://github.com/pragyaangaur/inkwell/pull/24) for #23, merged and in v1.5.1.
  - [x] Generic OPDS Library app, 20 home apps, `tap` on the right touch node and the 2-hour awake limit: [#25](https://github.com/pragyaangaur/inkwell/pull/25), [#28](https://github.com/pragyaangaur/inkwell/pull/28), [#29](https://github.com/pragyaangaur/inkwell/pull/29), [#31](https://github.com/pragyaangaur/inkwell/pull/31), merged and in v1.6.0 (common) and v1.7.0 (PW4).
  - [x] Software update over Wi-Fi with rollback: [#26](https://github.com/pragyaangaur/inkwell/pull/26) for #6, merged; in the beta builds v1.8.0-beta (common) and v1.9.0-beta (PW4) so far.

## Notes

Nothing here contains passwords, tokens, calendar addresses or Wi-Fi details.
Device findings are from one Paperwhite 4; other models may differ.

## License

MIT, see [LICENSE](LICENSE).
