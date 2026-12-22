#!/bin/sh
# Sleep screen: cycle through the pictures in /mnt/us/pictures, one per sleep
# (or per "Update while asleep" wake on the PW4).
#
# From Inkwell's kindle/linux/sleep-slideshow.sh.example
# (https://github.com/pragyaangaur/inkwell), kept here so it can be installed
# over USB even when the release examples are absent.
#
# Copy to /mnt/us/linux/sleep.sh, put PNG/JPEG/PGM images in /mnt/us/pictures
# (1072x1448 fills the PW4 screen), then pick "Your script" in
# Settings -> Sleep screen.
DIR=/mnt/us/pictures
NEXT=/mnt/us/linux/sleep-slideshow.next

list=$(ls "$DIR" 2>/dev/null | grep -iE '\.(png|jpe?g|pgm)$')
count=$(printf '%s\n' "$list" | grep -c .)
[ "$count" -gt 0 ] || exit 1
n=$(cat "$NEXT" 2>/dev/null)
case "$n" in '' | *[!0-9]*) n=0 ;; esac
echo $((n + 1)) >"$NEXT"
show-picture "$DIR/$(printf '%s\n' "$list" | sed -n "$((n % count + 1))p")"
