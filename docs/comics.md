# Comics in Books

Books reads CBZ and CBT archives (`.cbz`, `.cbt` in the launcher's file list).
It does **not** read CBR: that is a RAR archive, so unpack it to images and
repack as CBZ first. A new comic opens in **Panels** mode; the top menu toggles
between Panels and Whole page (`books.c`: `bk.mode = 2` on first open).

## Tested 2026-12-19

Built a four-page CBZ from [Pepper & Carrot, episode 1](https://www.peppercarrot.com/en/webcomic/ep01_Potion-of-Flight.html)
(The Potion of Flight, David Revoy, [CC BY 4.0](https://www.peppercarrot.com/en/about/index.html#license)),
copied it to `/mnt/us/documents/pepper-carrot-ep1.cbz` and opened it in Books.
The panel finder split the title header into five pieces — odd for a logo, but
it found the single wide panel on the first story page and filled the screen
with it:

![Inkwell Books showing one panel of Pepper & Carrot](images/comic-panels.png)

The footer reads `2 of 4 · 3/4`: page 2 of 4, panel 3 of 4. Panel detection
cuts along blank gutters first by row, then by column, so it works best on
pages with clear borders and white space, and less well on full-bleed art or a
decorative title. Books draws comics in stretched dithering (`blit_dither =
bk.comic`), which keeps the page smooth on e-ink.

## Making a CBZ

From a folder of numbered images:

```sh
zip -j comic.cbz pages/*.jpg     # names in reading order: 001.jpg, 002.jpg ...
```

Copy the result to `/mnt/us/documents/` over USB, or put it in the BookOrbit
library and use the Library app to download it onto the device. Books scans
that folder on start.

Injecting a page turn over SSH on a PW4 needs the touch device explicitly:

```sh
/usr/local/bin/tap 900 800 /dev/input/event2
```

The default in `tap` is `/dev/input/event1`, which is the power key on this
model. `CrossPoint Probe` lists the input devices if this changes on another
Kindle.

## Sources

Good starting points for legally free comics:

- [Pepper & Carrot](https://www.peppercarrot.com/) — open-source webcomic, CC BY 4.0; page images and print exports are available on the site.
- [Digital Comic Museum](https://digitalcomicmuseum.org/) and [Comic Book Plus](https://comicbookplus.com/) — public-domain golden age comics; pick the CBZ download where offered, or repack a CBR.
- [Internet Archive](https://archive.org/details/comics) — filter for public-domain or openly licensed items with CBZ files.
- [xkcd](https://xkcd.com/) — black-and-white art with excellent contrast, but you must package the images yourself.

Check the licence on each title; "free to read" does not always mean free to
redistribute, and it says nothing about stripping DRM from commercial comics.
