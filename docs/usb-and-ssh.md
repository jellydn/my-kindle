# USB, SSH and file transfer

## USB under Inkwell is a network link, not a drive

`boot.sh` unloads the storage gadget and loads `g_ether`, so plugging the
Kindle into a computer does **not** show `/Volumes/Kindle`. Instead:

| Side     | Address                               | What                                         |
| -------- | ------------------------------------- | -------------------------------------------- |
| Kindle   | 192.168.15.244/24                     | runs `udhcpd`, hands the computer an address |
| Computer | 192.168.15.201 (example, macOS `en9`) | plain Ethernet interface, no driver needed   |

The SSH server on that link listens on 22 and 2222 and is **key-only**
(`dropbear -s`). The Wi-Fi server on 2022 accepts a password.

To get the classic drive instead: on the Kindle, Settings → "Open the stock
Kindle UI once", then plug in; reboot afterwards to return to Inkwell.

## Setting up USB SSH login

`own-init` copies `/mnt/us/linux/authorized_keys` to `/root/.ssh/` at boot,
so the key goes there:

```sh
cat ~/.ssh/id_ed25519.pub | ssh -p 2022 root@<kindle> \
    'cat > /mnt/us/linux/authorized_keys && chmod 600 /mnt/us/linux/authorized_keys'
```

That takes effect at the next boot. To use it at once, also append it to the
running `/root/.ssh/authorized_keys`. Then:

```sh
ssh -i ~/.ssh/id_ed25519 root@192.168.15.244
```

## Moving files

The Alpine image has no SFTP server, so `scp` fails
(`sftp-server: not found`). Use a pipe instead:

```sh
# computer -> Kindle
tar cf - folder | ssh root@192.168.15.244 'tar xf - -C /mnt/us'

# Kindle -> computer
ssh root@192.168.15.244 'tar cf - -C /mnt/us documents' | tar xf - -C ~/Books
```

On macOS, `COPYFILE_DISABLE=1 tar --no-mac-metadata` keeps `._*` AppleDouble
files out of the archive; they confuse the Kindle's busybox tar.

For one file: `ssh root@<kindle> 'cat > /path/file' < file`.

## noexec

The userstore is mounted `vfat rw,noexec`. Anything on `/mnt/us` (scripts,
binaries) cannot run directly; `mount -o remount,exec /mnt/us` works until
the next reboot. Executables of our own therefore live inside the Alpine
image (`/usr/local/bin`), and only the stock-UI apps are run from the
userstore with a remount.

## Installing a PR build

To try an Inkwell branch or release on the device, with a backup on the
Kindle's drive and a `restore` step, see
[upstream-builds.md](upstream-builds.md). Do not put the Kindle to sleep over
SSH while testing: sleep turns off Wi-Fi, and only the power button wakes it.

## Long transfers and sleep

The Kindle sleeps after 15 minutes without a touch, and SSH pauses while it
sleeps. A long single-stream copy can therefore hang mid-transfer (both ends
block on the dead pipe). Copying file by file, with a retry, survives it:

```sh
while IFS= read -r p; do
    [ -s "$L/$p" ] && continue
    ssh root@<kindle> "cat '/mnt/us/documents/$p'" > "$L/$p.part" \
        && mv "$L/$p.part" "$L/$p"
done < list.txt
```
