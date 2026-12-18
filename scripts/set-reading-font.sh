#!/bin/sh
# Make Books render EPUBs in Literata 400.
#
#   SSHPASS='device password' scripts/set-reading-font.sh
#
# Only needed on a Books without pragyaangaur/inkwell#17. With #17, pick the
# font under Aa in the reading menu instead (see docs/reading-experience.md);
# installing that build replaces render.js, which removes this edit.
#
# MuPDF in Inkwell 1.1.0 does not scan /usr/share/fonts: installing a TTF there
# alone changes nothing (tested 2026-12-18 with `mutool draw`). A user CSS
# @font-face with an explicit path is what loads the face. This script adds
# four Literata faces to render.js; the original is kept at /root/render.js.orig
# and can be restored with `cp /root/render.js.orig /usr/local/share/inkwell/render.js`.
#
# Typography is deliberately left as upstream set it (1.45 line height,
# justified, 0.4em margins). Change that line only after reading a real page.
set -eu

RENDER=${KINDLE_RENDER_JS:-/usr/local/share/inkwell/render.js}
BACKUP=${KINDLE_RENDER_BACKUP:-/root/render.js.orig}
FONTS=${KINDLE_FONT_DIR:-/usr/share/fonts/inkwell}/literata

[ -f "$RENDER" ] || {
	echo "No render.js at $RENDER" >&2
	exit 1
}
[ -f "$FONTS/Literata-Regular.ttf" ] || {
	echo "Literata is not installed; run install-fonts.sh first" >&2
	exit 1
}

css="@font-face { font-family: Literata; font-style: normal; font-weight: 400; src: url('/usr/share/fonts/inkwell/literata/Literata-Regular.ttf'); } @font-face { font-family: Literata; font-style: italic; font-weight: 400; src: url('/usr/share/fonts/inkwell/literata/Literata-Italic.ttf'); } @font-face { font-family: Literata; font-style: normal; font-weight: 700; src: url('/usr/share/fonts/inkwell/literata/Literata-Bold.ttf'); } @font-face { font-family: Literata; font-style: italic; font-weight: 700; src: url('/usr/share/fonts/inkwell/literata/Literata-BoldItalic.ttf'); } body { font-family: Literata, serif !important; margin: 0.4em 0 !important; line-height: 1.45; } p { text-align: justify; hyphens: auto; margin-bottom: 0.65em; }"

[ -f "$BACKUP" ] || cp "$RENDER" "$BACKUP"
awk -v css="$css" \
	'/^setUserCSS\(/ { print "setUserCSS(\"" css "\", true);"; next } { print }' \
	"$RENDER" >"$RENDER.new"
mv "$RENDER.new" "$RENDER"

echo "Books now uses Literata; backup at $BACKUP"
echo "Restart Books (or reopen the book) for the change to take effect."
