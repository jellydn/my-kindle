#!/usr/bin/env bash
# Sync DRM-free books from Apple Books (iCloud) into a plain library folder.
#
# Apple stores books in ~/Library/Mobile Documents/iCloud~com~apple~iBooks/
# Documents as *unpacked* EPUB trees ("Title.epub" is a folder). This script
# repacks each tree into a real .epub and copies it out.
#
# Books bought from the Apple/iBooks store carry DRM (an
# META-INF/encryption.xml) and are skipped: no reader outside Apple's can open
# them. Books you imported yourself are plain EPUBs and work everywhere.
#
# Usage:
#   scripts/sync-apple-books.sh [DEST]        # default: ~/Books/books
#   scripts/sync-apple-books.sh --dry-run
#
# Env:
#   APPLE_BOOKS_DIR   override the iCloud Books folder
#   KINDLE_HOST       e.g. "root@192.168.1.39" + KINDLE_PORT to also copy
#                     the new books into /mnt/us/documents on the device
#   KINDLE_PORT       SSH port (Inkwell Wi-Fi is 2022)

set -eu

SRC="${APPLE_BOOKS_DIR:-$HOME/Library/Mobile Documents/iCloud~com~apple~iBooks/Documents}"
DEST="$HOME/Books/books"
DRY_RUN=0
for arg in "$@"; do
	case "$arg" in
	--dry-run) DRY_RUN=1 ;;
	-*)
		echo "unknown option: $arg" >&2
		exit 2
		;;
	*) DEST="$arg" ;;
	esac
done

[ -d "$SRC" ] || {
	echo "Apple Books folder not found: $SRC" >&2
	exit 1
}
STAGE=$(mktemp -d "${TMPDIR:-/tmp}/apple-books.XXXXXX")
trap 'rm -rf "$STAGE"' EXIT

# Repack an unpacked EPUB tree. The mimetype entry must be first and stored
# uncompressed, or strict readers reject the file.
repack() {
	dir="$1"
	out="$2"
	(
		cd "$dir" || exit 1
		zip -q -X0 "$out" mimetype
		find . -mindepth 1 -maxdepth 1 \
			! -name mimetype ! -name '._*' ! -name '.DS_Store' \
			! -name 'iTunesMetadata*' -print0 |
			xargs -0 zip -q -Xr9 "$out"
	)
}

# Cheap sanity check: valid zip, mimetype first and stored, container.xml there.
check_epub() {
	python3 - "$1" <<'PY'
import sys, zipfile
p = sys.argv[1]
with zipfile.ZipFile(p) as z:
    infos = z.infolist()
    first = infos[0]
    ok = (first.filename == "mimetype"
          and first.compress_type == zipfile.ZIP_STORED
          and z.read("mimetype").decode("ascii", "replace").strip() == "application/epub+zip"
          and "META-INF/container.xml" in z.namelist())
sys.exit(0 if ok else 1)
PY
}

total=0
done_n=0
skipped_drm=0
skipped_have=0
failed=0
for entry in "$SRC"/*.epub; do
	total=$((total + 1))
	name=$(basename "$entry")
	[ -d "$entry" ] || {
		echo "skip (not unpacked): $name"
		failed=$((failed + 1))
		continue
	}
	if [ -f "$entry/META-INF/encryption.xml" ]; then
		echo "skip (DRM): $name"
		skipped_drm=$((skipped_drm + 1))
		continue
	fi
	[ -s "$entry/mimetype" ] || {
		echo "skip (no mimetype): $name"
		failed=$((failed + 1))
		continue
	}
	if [ -s "$DEST/$name" ]; then
		skipped_have=$((skipped_have + 1))
		continue
	fi
	if [ "$DRY_RUN" = 1 ]; then
		echo "would copy: $name"
		done_n=$((done_n + 1))
		continue
	fi
	mkdir -p "$DEST"
	if repack "$entry" "$STAGE/$name" && check_epub "$STAGE/$name"; then
		mv "$STAGE/$name" "$DEST/$name"
		echo "copied: $name"
		done_n=$((done_n + 1))
	else
		echo "FAILED: $name" >&2
		rm -f "$STAGE/$name"
		failed=$((failed + 1))
	fi
done

echo "---"
echo "found=$total copied=$done_n already-there=$skipped_have drm-skipped=$skipped_drm failed=$failed"
echo "destination: $DEST"

# Optional: push the books that were just copied to an Inkwell Kindle.
if [ -n "${KINDLE_HOST:-}" ] && [ "$DRY_RUN" = 0 ] && [ "$done_n" -gt 0 ]; then
	port="${KINDLE_PORT:-2022}"
	echo "pushing $done_n book(s) to $KINDLE_HOST:/mnt/us/documents"
	for f in "$DEST"/*.epub; do
		[ -s "$f" ] || continue
		ssh -p "$port" "$KINDLE_HOST" "cat > '/mnt/us/documents/$(basename "$f")'" <"$f"
	done
	ssh -p "$port" "$KINDLE_HOST" sync
	echo "pushed"
fi
