# Library: browse BookOrbit from the Kindle

Inkwell has no OPDS client (upstream issue
[#14](https://github.com/pragyaangaur/inkwell/issues/14) asks for one), and its
Browser app fetches pages as text — it cannot download files. So the catalogue
is reached with a small native app, `Library`, built the same way as the Todo
app: Inkwell's own UI library plus `curl`.

A generic version is merged upstream in
[PR #25](https://github.com/pragyaangaur/inkwell/pull/25) (for issue #14): any
OPDS server, the address in `linux/library.conf` as `url =`, shelves, search
and paging. It was tested on this PW4 against BookOrbit, then the device was
put back to this app. It ships in v1.6.0 and v1.7.0; this page describes the
app in this repo, `scripts/library.c`.

What it does:

- fetches the BookOrbit OPDS feed over Wi-Fi and lists title and author;
- search box hits the same feed with `q=`;
- Previous / Next page through 50 at a time, Refresh refetches;
- tap a book → Download and read: the EPUB or PDF goes to
  `/mnt/us/documents` and opens in Books;
- books already fetched say "on device" and open again offline.

The catalogue is cached in `/mnt/us/library/catalog.tsv`, so a cold start with
no Wi-Fi still shows the last list.

## BookOrbit side: an OPDS user

OPDS does not accept the web login. Create a dedicated user — in the web UI
(Settings → OPDS) or with the API:

```sh
TOKEN=$(curl -s -H 'Content-Type: application/json' \
    -d '{"username":"ADMIN","password":"PASS"}' \
    http://localhost:8765/api/v1/auth/login | jq -r .accessToken)

curl -s -X POST -H "Authorization: Bearer $TOKEN" \
    -H 'Content-Type: application/json' \
    -d '{"username":"kindle","password":"a-long-password"}' \
    http://localhost:8765/api/v1/opds-users
```

The feed is then:

```
http://<mac-ip>:8765/api/v1/opds/catalog     # 38 entries, Basic auth
http://<mac-ip>:8765/api/v1/opds/recent
```

`curl -u kindle:... http://<mac-ip>:8765/api/v1/opds/catalog | head` is the
quickest check. Download links inside the feed point back at
`/api/v1/opds/<id>/download?...` and also need Basic auth; the token in the URL
is BookOrbit's delivery selection, not a credential.

## Kindle side

`/mnt/us/linux/library.conf` (mode 600) holds the three values:

```
server = http://192.168.1.38:8765
user   = kindle
pass   = ...
```

The binary lives in the Alpine image, because `/mnt/us` is `noexec`:

```sh
scp-like: ssh -p 2022 root@<kindle> "cat > /usr/local/bin/library" < out/library
ssh -p 2022 root@<kindle> 'chmod 755 /usr/local/bin/library'
```

Launcher line in `/etc/own/apps` (`cube` icon, right under Books):

```
Library|cube|/usr/local/bin/library
```

The home screen picks it up after it redraws (return to home, or reboot).

## Testing without the screen

The app has a headless mode, so the feed, the credentials and the parser can be
checked over SSH before touching the launcher:

```sh
ssh -p 2022 root@<kindle> '/usr/local/bin/library --check'
# server=http://192.168.1.38:8765 pagesize=50 total=38 entries=38
# 38 | Tidy First? | Kent Beck | -
```

`total` is the OPDS `opensearch:totalResults`; `entries` is what the parser
turned into tappable rows. They should match. A trailing `on-device` means that
book is already in `/mnt/us/documents`.

## Build

From an Inkwell source clone (`tools/fetch.sh` once for the sysroot):

```sh
tools/kcc -Ithird_party/stb -Wno-unused-function -s \
    -fstack-protector-strong -o out/library src/ui/library.c
```

Source kept here as `scripts/library.c`; drop it into `src/ui/` to build, the
same way as `todo.c`.

## Notes and limits

- Downloads are BookOrbit's "text-only" delivery EPUB for EPUB sources; they
  render fine in MuPDF, images included.
- It downloads, it does not sync back: a book read on the Kindle does not
  appear in BookOrbit unless the file is copied to the Mac.
- Reading position stays on the Kindle (Books keeps it per book) and is not
  reported to BookOrbit. That would need KOReader-style progress sync, which
  BookOrbit speaks and Books does not — another reason to watch issue #14.
- Re-running the sync from the Mac (`scripts/sync-apple-books.sh`) plus a
  Library refresh is the way new books reach the device.
