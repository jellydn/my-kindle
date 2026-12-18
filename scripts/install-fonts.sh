#!/bin/sh
# Install the OFL reading faces in fonts/ into Inkwell's MuPDF font folder.
#
#   SSHPASS='device password' scripts/install-fonts.sh
#   KINDLE_PORT=22 SSHPASS='...' scripts/install-fonts.sh   # USB, key-only
#
# Inkwell runs its own Alpine root, so the destination is
# /usr/share/fonts/inkwell inside that root, not /mnt/us. Files that are
# already there are kept, so re-running is safe. MuPDF picks the faces up as
# fallbacks; Books still prefers a font embedded in the EPUB unless the
# reading CSS asks for one (see docs/reading-experience.md).
set -eu

HOST=${KINDLE_HOST:-192.168.1.39}
PORT=${KINDLE_PORT:-2022}
DEST=${KINDLE_FONT_DIR:-/usr/share/fonts/inkwell}
here=$(cd "$(dirname "$0")/.." && pwd)
say() { printf '%s\n' "$*"; }

[ -n "${SSHPASS:-}" ] || {
	say "Set SSHPASS to the device password"
	exit 2
}

ssh_k() {
	sshpass -e ssh -p "$PORT" -o ConnectTimeout=15 \
		-o PreferredAuthentications=password -o PubkeyAuthentication=no \
		"root@$HOST" "$@"
}

say "Device: $HOST:$PORT, fonts: $DEST"
ssh_k "mkdir -p '$DEST'" || {
	say "Cannot reach the device"
	exit 1
}

before=$(ssh_k "ls '$DEST' | wc -l")
COPYFILE_DISABLE=1 tar -cf - -C "$here/fonts" literata atkinson-hyperlegible-next |
	ssh_k "tar -xkf - -C '$DEST'"
after=$(ssh_k "ls '$DEST' | wc -l")
say "Font files: $before -> $after"

# Rebuild fontconfig's cache when it exists, then show what MuPDF can see.
ssh_k "command -v fc-cache >/dev/null 2>&1 && fc-cache -f >/dev/null 2>&1 || true
command -v fc-list >/dev/null 2>&1 && fc-list : family | grep -i -E 'literata|atkinson' | sort -u || ls '$DEST' | grep -i -E 'literata|atkinson'"
