# E-ink refresh and ghosting

Ghosting on the PW4 came from a refresh counter that most screen updates
skipped. The fix is in
[pragyaangaur/inkwell#16](https://github.com/pragyaangaur/inkwell/pull/16)
(issue [#8](https://github.com/pragyaangaur/inkwell/issues/8)), tested on this
device. Until it is merged, the fix is only on a Kindle that runs that branch
(see [upstream-builds.md](upstream-builds.md)).

## Waveforms

Measured by the Inkwell project on this class of hardware:

| Waveform    | Time   | Used for                            |
| ----------- | ------ | ----------------------------------- |
| A2          | 190 ms | black and white only: typing, games |
| DU          | 380 ms | fast page updates                   |
| GC16 / GL16 | 660 ms | page changes with grey              |

Partial updates are fast but leave a faint trace of the last page. A full
GC16 flash of the whole screen clears it. Inkwell flashes every 6th page on the
PW4 and every 8th on the PW3.

## Why ghosting built up

Three things together:

- Only `flip()` counted toward the periodic flash. About 20 call sites send big
  partial updates straight through `refresh()`, and none of them counted:
  the Books menu and page slider, Terminal redraws, Chess boards, Quill
  answers, Wi-Fi and SSH lists.
- The counter was a static in each process. It started at 0 each time an app
  opened and each time home redrew after an app closed.
- Home redrew with a partial update after an app closed.

So a session of menus and app switches could go a long time without one full
flash, which matches the ghosting reported in #8.

## What #16 changes

- `refresh()` in `eink.h` is the one place that counts. Each partial update
  adds its share of the screen, so a half-screen update counts as half a page.
- Only a big GC16 or GL16 update becomes the flash. A2, DU and small updates
  count but do not flash, so typing, sketching and games do not flash in the
  middle.
- The first full-screen page of an app is always a full flash, and so is
  home after an app closes. This is a behaviour change on both boards.
- `full_refresh_pages = N` in `linux/display.conf` on the Kindle's drive sets
  the interval (1 to 100). Without it the defaults stay: 6 on the PW4, 8 on the
  PW3. The release ships `display.conf.example`.
- A tap on the clock on the home screen redraws home with a full flash.
- The on-screen keyboard prompt flashes when it opens and when it closes. On
  the PW4, typed text that stops changing gets a GC16 flash of only the
  changed region, because the REAGL redraw left the letters faint.

With [#17](https://github.com/pragyaangaur/inkwell/pull/17) on top, Books has
its own **Page flash** setting under Aa (every 1 to 16 pages, or Default from
`display.conf`), and a tap on the page number flashes at once.

## Device test (PW4, 2026-12-18)

A temporary build logged every update sent to the driver while touches were
injected over SSH:

- Every app's first page reached the driver as a full-screen GC16 flash, and
  home flashed after each app closed.
- In Books, page turns were REAGL partials and the 6th and 12th were full
  flashes. Opening the menu now counts.
- A tap on the clock sent a full flash. The brightness slider still sends no
  flash in the middle of a drag.
- The driver refused no update.

How much ghosting is left needs eyes on the panel; the logs cannot show it.
