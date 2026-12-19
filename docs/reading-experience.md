# Reading experience (Books)

Five Inkwell PRs, made from this device, add what Books lacked: fewer ghosts,
text settings, landscape, a dictionary and highlights. They are merged and
released in v1.4.0 (common) and v1.5.x (PW4 edition, which adds landscape);
see [upstream-builds.md](upstream-builds.md). The sections below say what
each one changes.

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

## Text settings with #17

[pragyaangaur/inkwell#17](https://github.com/pragyaangaur/inkwell/pull/17)
(issue [#9](https://github.com/pragyaangaur/inkwell/issues/9)) adds **Aa** to
the Books reading menu. It replaces the hand edits to `render.js` below:

| Setting      | Choices                                                       | Applies to            |
| ------------ | ------------------------------------------------------------- | --------------------- |
| Font size    | the 8 sizes of A− / A+                                        | books that reflow     |
| Font         | Book's own, Serif, Inter, and every family in `/mnt/us/fonts` | books that reflow     |
| Line spacing | Book's own, 1.2, 1.4, 1.6, 1.8                                | books that reflow     |
| Margins      | Narrow, Normal, Wide                                          | books that reflow     |
| Weight       | Normal, Dark (γ 1.4), Darker (γ 1.8)                          | everything but comics |
| Page flash   | Default (from `display.conf`), every 1 to 16 pages            | every book            |

- The settings are the same for every book and live in
  `linux/reader/settings.txt`. The defaults add no CSS.
- Fonts come from `fonts/` on the Kindle's drive, the stock reader's folder:
  one subfolder per family, such as `fonts/EB Garamond/`. Variable fonts such
  as `Literata[opsz,wght].ttf` work. The first device test found none of the
  six families there, because they used that layout; the PR now reads it.
- A new font, spacing or margin reopens the book (about 10 s on the PW4);
  the place keeps its fraction of the book.
- Weight is a curve applied as the page is drawn, so it needs no new layout.
  Darker started at γ 2.5, which the owner found too heavy on the panel.
- A tap on the page number flashes the screen at once. It used to turn the
  page.

With #17 installed, `scripts/install-fonts.sh` and `scripts/set-reading-font.sh`
are not needed: copy the fonts into `fonts/` and pick one under Aa. Installing
the build replaces `render.js`, which removes the `set-reading-font.sh` edit.

## Fonts (without #17)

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

A full flash runs every 6th page on the PW4 (8th on the PW3) to clear
ghosting. On a released build, most screen updates skip that count, which is
why ghosts build up (issue [#8](https://github.com/pragyaangaur/inkwell/issues/8)).
[#16](https://github.com/pragyaangaur/inkwell/pull/16) fixes the count, makes
the interval a setting in `linux/display.conf`, and flashes on a tap on the
home clock. Details and the waveform timings: [eink-refresh.md](eink-refresh.md).

## Landscape, dictionary and highlights

**Landscape** ([#18](https://github.com/pragyaangaur/inkwell/pull/18), issue
[#15](https://github.com/pragyaangaur/inkwell/issues/15)). Aa has an
Orientation row: Upright, Turned right or Turned left, kept per book. `eink.h`
gets a turned-screen layer: the app draws on a canvas lying down, and
`refresh()` copies each rectangle onto the panel a quarter turn round, so the
panel's own `rotate = 3` stays. Touches are turned the same way. On the PW4,
Atomic Habits went from 10 of 291 upright to 12 of 349 turned right, and
taps landed in the right zones. Not yet checked: sleep and wake while turned,
and a PDF or comic turned.

**Dictionary** ([#19](https://github.com/pragyaangaur/inkwell/pull/19), issue
[#12](https://github.com/pragyaangaur/inkwell/issues/12)). Hold a word for
500 ms and its entry opens in a card. Books reads StarDict dictionaries from
`documents/dictionaries` and KOReader's `koreader/data/dict`. With none, the
card's **Download** fetches WordNet (10 MB, SHA-256 checked). The Kindle's own
`.azw` dictionaries cannot be read. On the PW4 the download took about 10 s
and a hold on "Japanese" then showed its entry.

**Highlights and notes** ([#20](https://github.com/pragyaangaur/inkwell/pull/20),
issue [#13](https://github.com/pragyaangaur/inkwell/issues/13)). Hold a word,
then drag, and a bar offers Highlight, Note and Look up. **Highlights** in the
reading menu lists the book's passages, and its first row exports every book's
highlights to `documents/Inkwell Clippings.txt` in the format of the stock
`My Clippings.txt`. Highlights are kept in `linux/reader/<id>.notes` and found
again by their words after a font or orientation change. The device test
found that Go to missed a passage 5 pages from its estimate in a 1041-page
book; the PR now searches 2 pages plus 1% of the book.

Still missing: a device passcode, upstream issue
[#11](https://github.com/pragyaangaur/inkwell/issues/11).

On a release before v1.4.0, the alternatives are KOReader, Verso or
CrossPoint, which all have some of them; see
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
