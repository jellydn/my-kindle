#!/bin/sh
# Install the Inkwell apps from a branch build or a release onto the Kindle,
# with a backup on the Kindle's drive that `restore` puts back.
#
#   KINDLE_HOST=<kindle> scripts/inkwell-build.sh install ~/src/inkwell-highlights
#   KINDLE_HOST=<kindle> scripts/inkwell-build.sh install ~/Downloads/Inkwell-1.3.0.zip
#   KINDLE_HOST=<kindle> scripts/inkwell-build.sh list
#   KINDLE_HOST=<kindle> scripts/inkwell-build.sh restore feat-highlights-64d0b49
#
# A branch build is an Inkwell checkout after ./build-ui.sh: the apps in its
# out/ and its render.js. A release is the zip from GitHub; the apps are read
# out of its linux/alpine.img with debugfs (brew install e2fsprogs).
# Only the apps and render.js change. boot.sh and the rest of the Alpine image
# stay as they are; for those, install the release the upstream way.
#
# install first copies the Kindle's current apps, render.js and reading state
# (linux/reader) to linux/backup-pre-<label>, and stops if that folder exists.
# Go back to the home screen first: a running app keeps its old code until it
# starts again, and home keeps it until the next boot.
#
# SSH uses your key on port 2022 (Wi-Fi). With SSHPASS set it logs in with the
# device password instead. USB: KINDLE_HOST=192.168.15.244 KINDLE_PORT=2222.
set -eu

HOST=${KINDLE_HOST:?set KINDLE_HOST to the Kindle address}
PORT=${KINDLE_PORT:-2022}
APPS="home splash wifi settings notes sketch browser term chess books arxiv sshapp dashboard quill quill-code tap"
BIN=/usr/local/bin
RENDER=/usr/local/share/inkwell/render.js
LINUX=/mnt/us/linux

die() {
	printf '%s\n' "$*" >&2
	exit 1
}

ssh_k() {
	set -- -p "$PORT" -o ConnectTimeout=15 "root@$HOST" "$@"
	if [ -n "${SSHPASS:-}" ]; then
		sshpass -e ssh "$@"
	else
		ssh -o BatchMode=yes "$@"
	fi
}

# Copies the files in the build's bin/ to $BIN and its render.js over the old
# one. Each goes to a temporary name first, so a running app is not changed.
put_files() {
	printf '%s' "for f in $1/bin/*; do a=\${f##*/}; cp \$f $BIN/.\$a.new; chmod 755 $BIN/.\$a.new; mv $BIN/.\$a.new $BIN/\$a; done
cp $1/render.js $RENDER.new; mv $RENDER.new $RENDER"
}

install_build() {
	src=$1
	stage=$(mktemp -d)
	trap 'rm -rf "$stage"' EXIT
	mkdir "$stage/bin"
	if [ -d "$src" ]; then
		for a in $APPS; do
			if [ -f "$src/out/$a" ]; then cp "$src/out/$a" "$stage/bin/"; fi
		done
		cp "$src/src/rootfs$RENDER" "$stage/render.js"
		label=$(git -C "$src" rev-parse --abbrev-ref HEAD)-$(git -C "$src" rev-parse --short HEAD)
	else
		command -v debugfs >/dev/null || PATH=$PATH:$(brew --prefix e2fsprogs)/sbin
		unzip -p "$src" linux/alpine.img >"$stage/alpine.img"
		for a in $APPS; do
			debugfs -R "dump $BIN/$a $stage/bin/$a" "$stage/alpine.img" 2>/dev/null
		done
		debugfs -R "dump $RENDER $stage/render.js" "$stage/alpine.img" 2>/dev/null
		rm "$stage/alpine.img"
		find "$stage/bin" -type f -empty -delete
		label=$(basename "$src" .zip)
	fi
	label=$(printf '%s' "$label" | tr -c 'A-Za-z0-9._-' -)
	[ -n "$(ls "$stage/bin")" ] || die "No apps in $src (run ./build-ui.sh there first)"
	[ -s "$stage/render.js" ] || die "No render.js in $src"

	B=$LINUX/backup-pre-$label
	printf 'Installing %s: %s\n' "$label" "$(cd "$stage/bin" && echo *)"
	COPYFILE_DISABLE=1 tar -cf - -C "$stage" bin render.js | ssh_k "set -e
[ ! -e $B ] || { echo '$B exists: restore it, or remove it first' >&2; exit 1; }
mkdir -p $B/bin $B/new
tar -xf - -C $B/new
for f in $B/new/bin/*; do a=\${f##*/}; if [ -f $BIN/\$a ]; then cp $BIN/\$a $B/bin/; fi; done
cp $RENDER $B/render.js
if [ -d $LINUX/reader ]; then cp -R $LINUX/reader $B/reader; fi
$(put_files "$B/new")
rm -rf $B/new
echo \"$label installed \$(date)\" > $B/INSTALLED
sync"
	printf 'Done. Backup: %s\nUndo: scripts/inkwell-build.sh restore %s\n' "$B" "$label"
}

restore_build() {
	case $1 in '' | *[!A-Za-z0-9._-]*) die "Not a backup label: $1" ;; esac
	B=$LINUX/backup-pre-$1
	ssh_k "set -e
[ -d $B/bin ] && [ -f $B/render.js ] || { echo 'No backup made by this script at $B' >&2; exit 1; }
$(put_files "$B")
sync"
	printf 'Restored the apps and render.js from %s.\n' "$B"
	printf 'Reading state is unchanged. To put it back too: cp -p %s/reader/* %s/reader/\n' "$B" "$LINUX"
}

case ${1:-} in
install) install_build "${2:?usage: install <inkwell checkout | Inkwell-x.y.z.zip>}" ;;
restore) restore_build "${2:?usage: restore <label>}" ;;
list) ssh_k "for d in $LINUX/backup-pre-*; do [ -d \"\$d\" ] || continue; cat \$d/INSTALLED 2>/dev/null || echo \"\${d##*/backup-pre-} (not made by this script)\"; done" ;;
*) die "usage: $0 install <dir | zip> | list | restore <label>" ;;
esac
