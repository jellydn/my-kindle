# Syncing Apple Books to BookOrbit and the Kindle

Yes, this works — for books without DRM. `scripts/sync-apple-books.sh` does it
in one step.

## Where Apple keeps the files

```
~/Library/Mobile Documents/iCloud~com~apple~iBooks/Documents/
├── Tidy First.epub/          <- a *folder*, not a zip
│   ├── mimetype
│   ├── META-INF/
│   │   ├── container.xml
│   │   └── iTunesMetadata.plist
│   └── OEBPS/ (or OPS/ or text/)
```

Each book is an unpacked EPUB tree. That is why drag and drop fails: there is
no `.epub` file to grab. A repack (zip, `mimetype` first and uncompressed)
turns it back into a normal EPUB, and that is exactly what the script does.

The store container
(`~/Library/Containers/com.apple.BKAgentService/.../iBooks/Books`) is a
different thing: it is protected by TCC and unreadable without Full Disk
Access. The iCloud folder above is enough and needs no special permission.

## DRM

A book bought from the Apple/iBooks store carries DRM. Its tree contains
`META-INF/encryption.xml`, and no reader outside Apple's can open it — not
Books on the Kindle, not BookOrbit. The script skips those and names them.

On this library that was one book (_A Philosophy of Software Design_, Adobe
Digital Editions encryption). Re-buying it DRM-free (Kobo, publisher,
Standard Ebooks) is the only clean fix.

Books you imported yourself (Calibre, publisher download, PDFs mailed to
yourself) have no `encryption.xml` and copy fine.

## What the script does

```sh
scripts/sync-apple-books.sh              # -> ~/Books/books
scripts/sync-apple-books.sh --dry-run    # list, change nothing
scripts/sync-apple-books.sh /some/dir    # another destination
```

For every unpacked tree it:

1. skips anything with `META-INF/encryption.xml` (DRM);
2. skips anything already in the destination, so re-runs are cheap;
3. repacks with `zip` (mimetype stored first) and drops
   `.DS_Store`, `._*` and `iTunesMetadata.plist`;
4. checks the result (zip readable, mimetype first and stored,
   `META-INF/container.xml` present) before moving it into place.

Then BookOrbit picks it up on the next scan. To also push new books to the
Kindle, give it the device address:

```sh
KINDLE_HOST=root@192.168.1.39 KINDLE_PORT=2022 scripts/sync-apple-books.sh
```

(That is the Wi-Fi address; over the USB link it is `root@192.168.15.244`
with port 22 and the key.)

## Verifying the result

`mutool info` is **not** a valid EPUB check on this build: it prints
`cannot find version marker` even for EPUBs that Books reads every day. What
tells the truth is a render:

```sh
ssh -p 2022 root@192.168.1.39 \
  'mutool draw -q -o /tmp/p.png -r 60 -F png "/mnt/us/documents/Tidy First.epub" 3; ls -l /tmp/p.png'
```

A few hundred KB of PNG means the text laid out. All 18 synced books passed
on pages 1/3/8. Two harmless warnings show up:

- `unknown epub version: 3.0` — MuPDF 1.27 prints it for every EPUB 3 file and
  then renders normally.
- `css syntax error: unexpected token` — a stylesheet uses an attribute
  selector MuPDF does not parse; the page still lays out.

One visible wart: _Tidy First_ has an SVG cover, and page 1 comes out empty in
MuPDF. The text is fine from page 2 on.

## What does not sync

- **Reading position and highlights.** Apple keeps them in its own database;
  there is no export. The Kindle's Books app starts each synced book at page 1
  and tracks its own position from there.
- **Books that live only in iCloud.** A book that was never downloaded on this
  Mac has no folder yet; open it once in Apple Books and it appears.
- **Anything DRM'd**, as above.

There is no Apple API for this, so the sync is a script you run, not a live
daemon. Schedule it with `launchd` or cron if wanted.
