# 2026-12-19 — the stack is merged, and Verso starts from home

## Merged and released

Upstream merged the whole reading stack (#16 to #20) and the CI PR (#21) on
2026-12-18, then #24. It released them as v1.4.0 for both models and as
v1.5.0 and v1.5.1 for the PW4. v1.5.1 is the first release with Wi-Fi that
comes back after a sleep. A comment on #16 asks upstream to turn on stacked
PRs, so the next stack does not repeat its lower commits in every PR.

## More fixes from the same device

- **Wi-Fi after sleep (#24, merged).** Inkwell suspended the PW4 with the
  `bcmdhd` driver still loaded, and the chip did not recover. A new `wlan`
  script unloads the driver before a suspend and loads it after, as Amazon's
  firmware does. Tested on sleep and on boot.
- **Library (#25).** The Library app from this repo, made generic for any OPDS
  server, tested on the PW4 against BookOrbit.
- **Software update (#26).** Settings checks GitHub, verifies `SHA256SUMS`,
  stages the image, and `boot.sh` installs it at the next restart with
  automatic and manual rollback. Home apps, SSH host keys, `/root` and
  `/etc/own/keep` carry over. Tested on the PW4. It refuses releases up to
  1.5.1, so it starts with the first release that has it.
- **Home (#28)** shows 20 apps and no longer deletes hidden lines on a drag.
  **Tap (#29)** finds the touch panel, which is `event2` on the PW4.

See [../docs/upstream-builds.md](../docs/upstream-builds.md).

## Verso at home

Verso now runs under Inkwell from a home entry, with a Kindle mode that needs
no powerd (draft ShaderCompilation/Verso#118, findings on #102). Building it
on macOS found two upstream issues, #115 and #116. The owner reads in it
every day.

A port to the Xteink X4C is not feasible: the binary is 26.8 MB against a
7.9 MB app slot, and it uses 30–56 MB of RAM against 8 MB of PSRAM.

## Lessons

- The SSH port that answers over Wi-Fi changed between tests: 2022 one day,
  2222 another. Try both before assuming the Kindle is down.
- `scripts/inkwell-build.sh` copies apps and `render.js`, not a full image.
  #24 changes `own-init` and adds `wlan`, so it needs an image install.

## Still open

- An overnight battery test of `fix/awake-expiry` (2 h limit on Keep on while
  asleep, Suspend/Resume lines in `battery.log`); the result is in
  [../docs/battery.md](../docs/battery.md).
- #18: sleep and wake while turned.
