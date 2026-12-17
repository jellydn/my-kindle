# Reading fonts

Open-licensed faces for the Kindle's E Ink screen, kept here so a rebuild or a
fresh install can put them back without hunting for downloads.

| Folder | Family | Licence | Why |
| --- | --- | --- | --- |
| `literata/` | Literata | OFL 1.1 | Google Play Books' reading face; large x-height and clear shapes at 300 PPI |
| `atkinson-hyperlegible-next/` | Atkinson Hyperlegible Next | OFL 1.1 | Sans-serif with deliberately distinct letters; the fallback for small sizes |

Regular, italic, bold, bold italic, medium and medium italic are included.
Both families come from Google Fonts:

- https://github.com/googlefonts/literata
- https://github.com/googlefonts/atkinson-hyperlegible-next

The device already has Noto Serif, Bitter and Lexend Deca in
`/usr/share/fonts/inkwell/`; Bitter is the slab-serif alternative for small
text and needs no reinstall.

## Install

```sh
SSHPASS='<device password>' scripts/install-fonts.sh
```

It copies both families into `/usr/share/fonts/inkwell/` inside Inkwell's
Alpine root, keeps files that are already there, rebuilds the fontconfig cache
when the command exists, and prints the families the device can see.

## Making Books use one

MuPDF uses these as fallbacks; an EPUB with an embedded font still wins. To
force a face for every book, add it to the reading CSS (back up first):

```sh
ssh root@kindle 'cp /usr/local/share/inkwell/render.js /root/render.js.orig'
```

then put `font-family: Literata, serif !important;` in the `body` rule of
`setUserCSS` and restart the UI. Restore `/root/render.js.orig` to revert.
Details and the current CSS: [../docs/reading-experience.md](../docs/reading-experience.md).

Bookerly is not here on purpose: it ships with Amazon's firmware and is not
redistributable. It stays usable in the stock reader, not in an open build.
