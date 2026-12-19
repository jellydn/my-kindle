# Reading experience (Books)

## How Books renders

Inkwell's `Books` and `arXiv` apps render through MuPDF (1.27.2 on this
device): a `mutool run` process stays open with the document loaded, so a
page turn does not reload the file. The only reading CSS lives in
`/usr/local/share/inkwell/render.js`:

```js
setUserCSS(
  "body { margin: 0.4em 0 !important; line-height: 1.45; } \
p { text-align: justify; hyphens: auto; margin-bottom: 0.65em; }",
  true,
);
```

The `line-height` and paragraph margin are additions. Back up first
(`cp render.js /root/render.js.orig`) and restore to revert. MuPDF honours
CSS only partially, so a change must be checked by reading a real book.

Ideas worth trying in that line:

- `text-indent: 1.5em` and no paragraph margin, for books that come out as a
  wall of text;
- `hyphens: none`, if the hyphenation dictionaries look odd;
- a narrower body (`margin: 0.4em 1em`) for shorter lines.

## Fonts

Inkwell ships nine TTFs in `/usr/share/fonts/inkwell/`: Inter (UI), Cormorant
Garamond (display serif), Caveat, JetBrains Mono and DejaVu chess symbols.
Added here (all OFL): Noto Serif (regular/bold/italic), Bitter
(regular/medium/bold), Lexend Deca (regular/medium/bold), and — kept in
[../fonts/](../fonts/) with an install script — Literata and Atkinson
Hyperlegible Next (regular, italic, bold, bold italic, medium, medium italic).

**MuPDF 1.27.2 on this device does not scan `/usr/share/fonts`.** Dropping a
TTF into that folder changes nothing: on 2026-12-18, plain `font-family:
Literata` and `font-family: Bitter` rendered identically to `serif`, even after
copying `Literata-Regular.ttf` to the top level. The only family that did
resolve was `Noto Serif`, which turned out to be MuPDF's own bundled face —
renaming the installed `NotoSerif-Regular.ttf` away changed nothing. What does
work is a CSS `@font-face` with an explicit path (verified with `mutool draw`
and in a real EPUB). So installing fonts and pointing CSS at them are two
separate steps:

```sh
SSHPASS='<device password>' scripts/install-fonts.sh
SSHPASS='<device password>' scripts/set-reading-font.sh
```

`set-reading-font.sh` adds four Literata faces to `render.js`, sets
`body { font-family: Literata, serif !important; }` and keeps the existing
margins, line height and paragraph spacing. It backs `render.js` up to
`/root/render.js.orig`; restore with `cp /root/render.js.orig
/usr/local/share/inkwell/render.js`. Reopen the book to pick the change up —
`mutool run` reads `render.js` when the render helper starts.

On 2026-12-18 the alternative layout (1.25 line height, left aligned, 1em
side margins) was rendered and compared on the same paragraphs. The decision
was to keep upstream's 1.45 / justified / 0.4em: Literata is the only change to
the reading CSS.

Comparison at reading size — 11 pt, 300 ppi, the page width of this device:
![Literata, Bitter and Atkinson Hyperlegible Next at Paperwhite scale](images/reader-fonts.png)

With `font-family: … !important` in the user CSS, Literata applies to every
book, including those with an embedded font. Bookerly is deliberately absent:
it ships with Amazon's firmware and cannot be redistributed.

But Books prefers fonts embedded in the EPUB. The bigger win is preparing
the book in Calibre first: embed a screen-friendly serif (Literata, Charter,
Bitter), strip publisher margins, fix broken metadata.

See [comics.md](comics.md) for CBZ files and Books' Panels mode.

## Refresh behaviour

Measured by the Inkwell project on this class of hardware:

| Waveform    | Time   | Used for                            |
| ----------- | ------ | ----------------------------------- |
| A2          | 190 ms | black and white only: typing, games |
| DU          | 380 ms | fast page updates                   |
| GC16 / GL16 | 660 ms | page changes with grey              |

A full flash runs every 6th page on the PW4 (8th on the PW3) to clear
ghosting. This is compiled into each app, not a setting; the ghosting report
is upstream issue [#8](https://github.com/pragyaangaur/inkwell/issues/8).

## What is missing in Books

- Landscape reading. `books.c` lays out every page at the fixed `W x VIEW_H`
  and blits the PGM straight to the framebuffer, and `eink.h` pins the PW4
  panel at `rotate = 3`. Some books (wide tables, illustrations) would read
  better sideways. Requested upstream as
  [pragyaangaur/Inkwell#15](https://github.com/pragyaangaur/inkwell/issues/15);
  it needs both a swapped layout size and a transposed blit, not just a panel
  rotation.
- Dictionary and word lookup: upstream issue [#12](https://github.com/pragyaangaur/inkwell/issues/12).
- Highlights, notes and comments: upstream issue [#13](https://github.com/pragyaangaur/inkwell/issues/13).
- A device passcode: upstream issue [#11](https://github.com/pragyaangaur/inkwell/issues/11).

Until those exist, the alternatives are KOReader, Verso or CrossPoint, which
all have some of them; see
[../experiments/reader-comparison.md](../experiments/reader-comparison.md).
Verso is the one already installed that has dictionaries, highlights and
notes, and on 2026-12-18 the device owner called it the best reading experience
of all the readers tried here. It needs the stock UI; this page is about the
Inkwell-native alternative.

## Dashboard reading stats

`dashboard-fetch` (patched, see `scripts/dashboard-reading-stats.patch`)
shows on the Dashboard:

- the last book and its progress, read from `/mnt/us/linux/reader/*.txt`;
- how many books have been opened;
- the open items of the Todo app from `/mnt/us/todo/todo.txt`.

## Battery notes

- Sleep after 15 minutes without a touch, or with the power button.
- The Dashboard keeps the device awake while open, so do not leave it up for
  days without the charger.
- Books reopens on the exact page after sleep.
