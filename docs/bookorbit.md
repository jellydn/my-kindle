# BookOrbit library server

[BookOrbit](https://bookorbit.app) is a self-hosted book library (web UI,
reader, OPDS, KOReader sync) that runs in Docker. Here it runs on the Mac and
holds a backup of everything from the Kindle.

## Setup used

```
~/Books/
├── docker-compose.yml     # from the bookorbit repo
├── .env                   # config and secrets (chmod 600)
├── justfile               # up / logs / update / down
├── books/                 # the library (mounted as /books)
├── data/app/              # app data
└── data/postgres/         # PostgreSQL 18 + pgvector
```

`.env` holds `APP_URL`, `APP_PORT=8765`, `BOOKS_HOST_PATH=./books`,
`PUID`/`PGID`, the database credentials, `JWT_SECRET` and
`SETUP_BOOTSTRAP_TOKEN` (generated with `openssl rand`). The web UI is at
`http://<mac-ip>:8765`; the first visit asks for the bootstrap token to
create the admin account.

Start it with `docker-compose up -d` (or `just up`). The app container is
stateless: settings live in `data/app`, books in `books/`.

## Backing up the Kindle library

All books from `/mnt/us/documents` were copied to `~/Books/books` over SSH
(per-file, resumable, see [../docs/usb-and-ssh.md](../docs/usb-and-ssh.md)):
36 books (EPUB, MOBI, AZW/AZW3, PDF), about 375 MB.

## Books from Apple Books

The Mac's Apple Books library is a second source: 18 DRM-free EPUBs were
repacked out of Apple's unpacked format and added to `books/` (one store
purchase was DRM'd and stayed behind). See
[apple-books-sync.md](apple-books-sync.md).

## Triggering a scan from the command line

The web UI has a scan button, but the API also works. The NestJS API lives
under `/api/v1`:

```sh
TOKEN=$(curl -s -H 'Content-Type: application/json' \
    -d '{"username":"USER","password":"PASS"}' \
    http://localhost:8765/api/v1/auth/login | jq -r .accessToken)

curl -s -X POST -H "Authorization: Bearer $TOKEN" \
    http://localhost:8765/api/v1/scanner/libraries/1/scan

curl -s -H "Authorization: Bearer $TOKEN" \
    'http://localhost:8765/api/v1/scanner/libraries/1/scan-history?limit=2'
```

Useful endpoints: `GET /api/v1/libraries` (list), `POST /api/v1/libraries`
(`{"name","icon","folders"}` creates one), `GET /api/v1/libraries/<id>/stats`
(book and format counts).

The scan groups multiple formats of the same title into one book entry
(36 files became 20 books in the library).

## Related

- Inkwell question about OPDS/sync support: [issue #14](https://github.com/pragyaangaur/inkwell/issues/14).
- BookOrbit speaks KOReader progress sync, which could pair with a reader
  that supports it later.
