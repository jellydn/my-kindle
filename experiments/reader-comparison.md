# Reader comparison on a Paperwhite 4 under Inkwell

All readers were tried on the same PW4 with Inkwell running. None of these is
a recommendation to replace Books; the point is which ones can even run.

| Reader                             | What it is                                                             | Can it run under Inkwell? | Result                                                                                                       |
| ---------------------------------- | ---------------------------------------------------------------------- | ------------------------- | ------------------------------------------------------------------------------------------------------------ |
| **Inkwell Books**                  | Inkwell's own app, MuPDF rendering                                     | Yes, native               | Works. The baseline: EPUB/PDF/MOBI/FB2, 8 sizes, justified + hyphenated, per-book position, PDF columns mode |
| **CrossPoint (crosspoint-kindle)** | Static ARM/musl port of the ESP32 reader's simulator HAL, FBInk output | Yes, from the launcher    | Works, confirmed interactively. See the lesson below                                                         |
| **KOReader**                       | Stock Kindle build on the userstore (v2026.03)                         | Only with hacks           | Needs `/mnt/us` remounted exec and the stock glibc loader via the `kindle` chroot. It started and then hung  |
| **ShamsaInk**                      | Farsi-first EPUB reader (Go + Rust)                                    | Tried from the launcher   | Drew its library (2.1 s) and then hung, no error in its log                                                  |
| **Verso**                          | Rust EPUB/PDF reader with dictionaries and highlights                  | Installed, not validated  | PW4 is "reported working" upstream. Files are on the userstore; not yet tested under Inkwell                 |
| **AnkINK**                         | Anki review client                                                     | No                        | Draws through Amazon's Mesquite browser, which only exists in the stock UI. Installed for stock-UI use       |

## The lesson

Readers that draw straight to the framebuffer through **FBInk** and keep
their own touch loop (CrossPoint) work. Readers that pause Amazon's framework
and expect **powerd/lipc** events (KOReader, ShamsaInk) draw once and then
hang waiting for input or power events that never arrive under Inkwell.

A related trap: crosspoint-kindle froze when started from **KUAL in the stock
UI** on this PW4 (the log stops during input setup, right after power-key
detection, because powerd/Xorg own the devices there). It was reported
upstream as [chamnit/crosspoint-kindle#10](https://github.com/chamnit/crosspoint-kindle/issues/10).
Under Inkwell it works.

## Practical verdict

- For daily reading: **Books**, with prepared EPUBs and the CSS tweaks in
  [../docs/reading-experience.md](../docs/reading-experience.md).
- For dictionaries/highlights once it runs: **Verso** is the most complete
  candidate already on the device.
- CrossPoint was removed after comparing: good engine, but no advantage over
  MuPDF for this use.
