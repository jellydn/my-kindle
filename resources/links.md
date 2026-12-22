# Links and upstream issues

## Jailbreak (before any of this)

- Wiki: https://kindlemodding.org/ — start at the landing page: https://kindlemodding.org/jailbreaking/index.html
- Wizard (serial + firmware → the jailbreak for that pair): https://kindlemodding.org/jailbreak-wizard.html
- Our device's own route, with the ranges checked: [../docs/jailbreak.md](../docs/jailbreak.md)

## Inkwell (the system on the Kindle)

- Project: https://github.com/pragyaangaur/Inkwell
- PW4 port: https://github.com/akaped/Inkwell
- The device page of our own setup notes: [../docs/getting-started.md](../docs/getting-started.md)

Issues opened from this device:

| Issue                                                    | Topic                                                  |
| -------------------------------------------------------- | ------------------------------------------------------ |
| [#8](https://github.com/pragyaangaur/inkwell/issues/8)   | Persistent UI ghosting on the PW4                      |
| [#9](https://github.com/pragyaangaur/inkwell/issues/9)   | Improve EPUB reading: typography and E Ink settings    |
| [#11](https://github.com/pragyaangaur/inkwell/issues/11) | Optional passcode to lock the device                   |
| [#12](https://github.com/pragyaangaur/inkwell/issues/12) | Dictionary and word lookup in Books                    |
| [#13](https://github.com/pragyaangaur/inkwell/issues/13) | Highlights, notes and comments in Books                |
| [#14](https://github.com/pragyaangaur/inkwell/issues/14) | Plans for a library server like BookOrbit (OPDS, sync) |
| [#15](https://github.com/pragyaangaur/inkwell/issues/15) | Landscape reading in Books                             |
| [#23](https://github.com/pragyaangaur/inkwell/issues/23) | Wi-Fi does not come back after suspend on the PW4      |
| [#27](https://github.com/pragyaangaur/inkwell/issues/27) | `tap` sends touches to the power chip on the PW4       |
| [#39](https://github.com/pragyaangaur/inkwell/issues/39) | Touchy-pad style USB touchpad / macropad app           |
| [#41](https://github.com/pragyaangaur/inkwell/issues/41) | Direction: community app catalog / app store           |

Pull requests from this device, from [jellydn/inkwell](https://github.com/jellydn/inkwell). Device test results are in [../docs/upstream-builds.md](../docs/upstream-builds.md).

| PR                                                     | Issue | Topic                                                    | State  |
| ------------------------------------------------------ | ----- | -------------------------------------------------------- | ------ |
| [#16](https://github.com/pragyaangaur/inkwell/pull/16) | #8    | Count every refresh, configurable interval, manual flash | merged |
| [#17](https://github.com/pragyaangaur/inkwell/pull/17) | #9    | Text and display settings (Aa page)                      | merged |
| [#18](https://github.com/pragyaangaur/inkwell/pull/18) | #15   | Landscape reading                                        | merged |
| [#19](https://github.com/pragyaangaur/inkwell/pull/19) | #12   | Dictionary lookup (StarDict)                             | merged |
| [#20](https://github.com/pragyaangaur/inkwell/pull/20) | #13   | Highlights and notes                                     | merged |
| [#21](https://github.com/pragyaangaur/inkwell/pull/21) |       | CI builds and releases with GitHub Actions               | merged |
| [#24](https://github.com/pragyaangaur/inkwell/pull/24) | #23   | Unload the PW4 Wi-Fi driver around a suspend             | merged |
| [#25](https://github.com/pragyaangaur/inkwell/pull/25) | #14   | Library: browse and download from any OPDS server        | merged |
| [#26](https://github.com/pragyaangaur/inkwell/pull/26) | #6    | Software update over Wi-Fi with a fallback image         | merged |
| [#28](https://github.com/pragyaangaur/inkwell/pull/28) |       | Home shows up to 20 apps, keeps lines past the limit     | merged |
| [#29](https://github.com/pragyaangaur/inkwell/pull/29) | #27   | `tap` finds the touch panel                              | merged |
| [#31](https://github.com/pragyaangaur/inkwell/pull/31) |       | Suspend after 2 hours even with Keep on while asleep     | merged |

Releases: upstream [v1.4.0](https://github.com/pragyaangaur/inkwell/releases/tag/v1.4.0) (common) and [v1.5.1](https://github.com/pragyaangaur/inkwell/releases/tag/v1.5.1) (PW4 edition), then [v1.6.0](https://github.com/pragyaangaur/inkwell/releases/tag/v1.6.0) and [v1.7.0](https://github.com/pragyaangaur/inkwell/releases/tag/v1.7.0); software update (#26) in the betas [v1.8.0-beta.2](https://github.com/pragyaangaur/inkwell/releases/tag/v1.8.0-beta.2) and [v1.9.0-beta.2](https://github.com/pragyaangaur/inkwell/releases/tag/v1.9.0-beta.2); fork prereleases [v1.4.0-stack.1](https://github.com/jellydn/inkwell/releases/tag/v1.4.0-stack.1) and [v1.4.0-stack.2](https://github.com/jellydn/inkwell/releases/tag/v1.4.0-stack.2).

## Readers

- Books (built in) - MuPDF: https://mupdf.com
- CrossPoint: https://github.com/crosspoint-reader/crosspoint-reader
  - Kindle port: https://github.com/chamnit/crosspoint-kindle
  - PW4 freeze report: https://github.com/chamnit/crosspoint-kindle/issues/10 — v0.3.2 (2026-12-16) removes the power-key grab, logs each input device and adds a 45 s start-up watchdog
  - v0.3.2 test (still frozen, one stage later): https://github.com/chamnit/crosspoint-kindle/issues/10#issuecomment-7792275822
- KOReader: https://github.com/koreader/koreader
- Verso: https://github.com/ShaderCompilation/Verso
  - Inkwell / replacement-home support question, with device findings: https://github.com/ShaderCompilation/Verso/issues/102
  - Powerd-free Kindle mode, so Verso runs under Inkwell (draft PoC): https://github.com/ShaderCompilation/Verso/pull/118
  - macOS build issues found on the way: https://github.com/ShaderCompilation/Verso/issues/115 (crengine-sys host build), https://github.com/ShaderCompilation/Verso/issues/116 (tests)
  - Not portable to the Xteink X4C: a 26.8 MB binary against a 7.9 MB app slot, and 30–56 MB RSS against 8 MB PSRAM
- ShamsaInk: https://github.com/ardeshirj/shamsaink
- AnkINK: https://github.com/nimamox/AnkINK

## Library server

- BookOrbit: https://bookorbit.app (https://github.com/bookorbit/bookorbit)
- Local notes: [../docs/bookorbit.md](../docs/bookorbit.md)

## Sibling repos

- my-xteink: https://github.com/jellydn/my-xteink
- my-ai-tools: https://github.com/jellydn/my-ai-tools
- X4C/PW4 comparison (merged): https://github.com/jellydn/my-xteink/blob/main/experiments/device-comparison.md
- Kindle candidates in that repo: https://github.com/jellydn/my-xteink/blob/main/resources/kindle-firmware.md
