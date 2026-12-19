# 2026-12-18 — five fixes sent upstream

## From issues to a stack

The upstream issues opened from this device (#8, #9, #12, #13, #15) became
five PRs on Inkwell, each built on the one before:

```text
#16 ghosting  →  #17 text settings  →  #18 landscape  →  #19 dictionary  →  #20 highlights
```

The branches live in the fork [jellydn/inkwell](https://github.com/jellydn/inkwell).
GitHub cannot base a PR on a branch that exists only in a fork, so every PR
targets `main` and says which of its commits to review. Each branch had its
own worktree under `~/src` (`inkwell`, `inkwell-epub-typography`,
`inkwell-landscape`, `inkwell-dictionary`, `inkwell-highlights`), and
`gh stack rebase` moved the upper branches after a fix lower down without
trouble.

## The ghosting cause

Only `flip()` counted toward the full flash, about 20 other calls sent big
partial updates uncounted, and the count started at 0 in every app. So a
session of menus and app switches rarely flashed. #16 counts every update by
its area, reads `full_refresh_pages` from `linux/display.conf` (6 on the PW4)
and flashes on a tap on the home clock. See [../docs/eink-refresh.md](../docs/eink-refresh.md).

## What the device found

Each PR was installed on the PW4 and driven with injected touches. The host
tests passed before every install; the device still found three things:

- **#17:** Books found none of the six families in `/mnt/us/fonts`, because
  they use the stock reader's layout (one folder per family, variable fonts
  such as `Literata[opsz,wght].ttf`). Fixed in the PR.
- **#17:** Darker (γ 2.5) was too heavy on the panel. Now Dark is γ 1.4 and
  Darker γ 1.8.
- **#20:** Go to missed a highlight 5 pages from its estimate in a 1041-page
  book, because a long book does not reflow evenly. The search now reaches
  2 pages plus 1% of the book.

The Kindle's own `.azw` dictionaries cannot be read, so #19 reads StarDict
and offers to download WordNet.

## Two lessons for the next test

- Sleeping the Kindle over SSH turns off Wi-Fi. SSH cannot wake it; someone
  must press the power button. After that wake the SSH key was refused until
  it went into `linux/authorized_keys` again.
- Each install backed up the old files to `linux/backup-pre-*` on the drive
  first. That is now `scripts/inkwell-build.sh`, with `restore`; see
  [../docs/upstream-builds.md](../docs/upstream-builds.md).

## Still open

- #18: sleep and wake while turned, and a PDF or comic turned.
- Review and merge upstream, from #16 down.
