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

Pull requests from this device (stacked, from [jellydn/inkwell](https://github.com/jellydn/inkwell); merge from #16 down). Device test results are in [../docs/upstream-builds.md](../docs/upstream-builds.md#the-open-prs).

| PR                                                     | Fixes | Topic                                                    |
| ------------------------------------------------------ | ----- | -------------------------------------------------------- |
| [#16](https://github.com/pragyaangaur/inkwell/pull/16) | #8    | Count every refresh, configurable interval, manual flash |
| [#17](https://github.com/pragyaangaur/inkwell/pull/17) | #9    | Text and display settings (Aa page)                      |
| [#18](https://github.com/pragyaangaur/inkwell/pull/18) | #15   | Landscape reading                                        |
| [#19](https://github.com/pragyaangaur/inkwell/pull/19) | #12   | Dictionary lookup (StarDict)                             |
| [#20](https://github.com/pragyaangaur/inkwell/pull/20) | #13   | Highlights and notes                                     |

## Readers

- Books (built in) - MuPDF: https://mupdf.com
- CrossPoint: https://github.com/crosspoint-reader/crosspoint-reader
  - Kindle port: https://github.com/chamnit/crosspoint-kindle
  - PW4 freeze report: https://github.com/chamnit/crosspoint-kindle/issues/10 — v0.3.2 (2026-12-16) removes the power-key grab, logs each input device and adds a 45 s start-up watchdog
  - v0.3.2 test (still frozen, one stage later): https://github.com/chamnit/crosspoint-kindle/issues/10#issuecomment-7792275822
- KOReader: https://github.com/koreader/koreader
- Verso: https://github.com/ShaderCompilation/Verso
  - Inkwell / replacement-home support question: https://github.com/ShaderCompilation/Verso/issues/102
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
