# Before Inkwell: the jailbreak

Everything in this repo assumes a jailbroken Kindle. This page is the way in:
what the jailbreak is, where the current instructions live, and how the device
here got to firmware 5.18.1 with Inkwell on top.

The instructions are not copied here on purpose. They change with every Amazon
firmware release, and a stale copy is worse than a link.

## Start here

| Page                                                                                     | Why                                                                                                      |
| ---------------------------------------------------------------------------------------- | -------------------------------------------------------------------------------------------------------- |
| [kindlemodding.org](https://kindlemodding.org/)                                          | The wiki. News, current jailbreaks, tools.                                                               |
| [Jailbreaking Your Kindle](https://kindlemodding.org/jailbreaking/index.html)            | Read this **first, top to bottom** — the wiki is blunt about it.                                         |
| [Find my Jailbreak](https://kindlemodding.org/jailbreak-wizard.html)                     | Enter the serial and firmware, get the exact jailbreak for them.                                         |
| [Prevent Automatic Updates](https://kindlemodding.org/jailbreaking/prevent-auto-update/) | Fill the storage so an update cannot download mid-process.                                               |
| [What's Next?](https://kindlemodding.org/jailbreaking/whats-next/index.html)             | Scriptlets, package manager, KUAL, KOReader, after the jailbreak.                                        |
| [FAQ](https://kindlemodding.org/jailbreaking/faq/index.html)                             | Recovery, OOBE bypass, [unjailbreaking](https://kindlemodding.org/jailbreaking/faq/unjailbreaking.html). |
| [Kindle Hacking](https://kindlemodding.org/kindle-hacking/index.html)                    | Models table, debug commands, hotfix, the user-mode boot process.                                        |

Two points from that landing page matter more than the rest:

- A jailbreak only allows running your own code. It is a process, not an
  operating system: the stock UI, the store and Kindle Unlimited keep working.
- You cannot downgrade firmware without a jailbreak first, and Amazon patches
  jailbreaks, so the firmware version decides everything. Check it in
  `Settings → Device options → Device info` before planning anything.

## Which jailbreak applies to this device

Paperwhite 4 (10th gen, 32 GB), stock firmware `Kindle 5.18.1 (441761 025)`.
The drive still holds the jailbreak's own log, `/mnt/us/adbreak.log`, so the
route this device took is not a guess: **AdBreak 1.0.0**, the ad-supported
edition of the 5.18.1 jailbreak. It installed the Amazon developer keys
(`pubdevkey01.pem`), turned on the developer and `/mnt/us` exec flags, and ended
with "Please Install HOTFIX now".

Running the wiki's own data through its wizard for this model and version gives
the alternatives:

| Jailbreak   | Firmware range      | Notes                                                                    |
| ----------- | ------------------- | ------------------------------------------------------------------------ |
| SpringBreak | 5.18.1 – 5.18.1.1.1 | PW4/KT4 range; needs a registered device.                                |
| Sanctuary   | 5.16.4 – 5.18.3     | Also covers this version.                                                |
| WinterBreak | 5.6.1.1 – 5.18.0.2  | Too old for 5.18.1: the wiki says it does not work on 5.18.1 and beyond. |
| AdBreak     | 5.18.1 – 5.18.5.0.1 | Ad-supported edition; **what this device used**.                         |

So a PW4 on 5.18.1 is past WinterBreak: the wizard offers AdBreak on the
ad-supported edition and SpringBreak or Sanctuary otherwise. Do not trust this
table for another device or another firmware: the wizard reads the same ranges
from the wiki's `jailbreaks.json`, and the wiki updates it.

## What the jailbreak leaves behind

The jailbreak does not install a UI. It installs a way to run other things, and
that is what shows up on this device's drive and in `/usr`:

| Piece              | What it does here                                                                                                                         |
| ------------------ | ----------------------------------------------------------------------------------------------------------------------------------------- |
| Developer keys     | `pubdevkey01.pem` from AdBreak, so Amazon's updater accepts signed packages.                                                              |
| Hotfix             | The post-jailbreak patch from the wiki; AdBreak's log ends with "Please Install HOTFIX now".                                              |
| KUAL + MRPI + KPM  | `/mnt/us/extensions` (KUAL, MRInstaller, AnkINK, kterm, kindlefetch, renameotabin) and `/mnt/us/kpm`. Packages install from `mrpackages`. |
| A scriptlet runner | The `.sh` files in `/mnt/us/documents` (Books, Library, Verso).                                                                           |
| `renameotabin`     | Renames Amazon's OTA binaries; the belt to the update-blocking braces.                                                                    |

AdBreak's log is worth keeping (`/mnt/us/adbreak.log`): it records which keys
and flags were set, so when something on the Amazon side misbehaves later there
is a record without a reflash.

Inkwell is the next layer: it replaces the stock UI at boot, using the same
Amazon kernel and upstart. See [getting-started.md](getting-started.md) for how
that boot works, and [usb-and-ssh.md](usb-and-ssh.md) for getting a shell.

## Order that worked (stock Kindle to this repo)

1. Jailbreak on stock 5.18.1 with AdBreak, following the wizard's page and the
   wiki's warnings, with the device filled and updates blocked, then the hotfix.
2. Keep KUAL, MRPI and KPM; they are the escape hatch if a custom UI ever
   fails.
3. Install Inkwell for the PW4 from https://github.com/akaped/Inkwell, which
   shares Amazon's kernel and boots through its own upstart job.
4. Only then the extras in this repo: apps, fonts, the Library app and the
   Dashboard.

The one irreversible step in that list is none — the jailbreak can be removed
(see the FAQ) and Inkwell is a file on the drive. What is easy to lose is the
jailbreak itself to an automatic update, which is why filling the storage and
blocking OTA comes before anything else.
