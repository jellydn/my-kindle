# Dashboard

![Dashboard: weather, calendar, AI usage, reading and to-do](images/dashboard.png)

The Dashboard app shows the weather, the next days, the calendar events, and a
section of labelled lines. The lines here come from
[`../scripts/dashboard-lines.sh`](../scripts/dashboard-lines.sh), copied to
`linux/dashboard-lines.sh` on the Kindle's drive. Inkwell's `dashboard-fetch`
runs it at each fetch and shows the `srvtitle` and `line` rows it prints, also
without a `server =` entry (the hook in
[jellydn/inkwell `feat/dashboard-lines`](https://github.com/jellydn/inkwell/tree/feat/dashboard-lines),
proposed upstream).

## Why a script on the drive

Two patches to `/usr/local/bin/dashboard-fetch` did this before, with
`server = local` in `dashboard.conf` to keep the section on screen. The update
to 1.8.0-beta.9 over Wi-Fi replaced `/usr/local/bin`, so both were gone and the
stock script read `local` as an address (`Server: unknown url type`). The drive
stays through updates, so the script does too. Take `server = local` out of
`dashboard.conf` when you switch.

## Reading and to-do lines

- last book, page and progress, read from Books' state files in
  `/mnt/us/linux/reader/`;
- how many books have been opened;
- the open items of the Todo app (`0<TAB>text` lines in `/mnt/us/todo/todo.txt`).

## AI usage

[CodexBar](https://github.com/steipete/CodexBar) on the Mac knows the numbers;
the Kindle has neither the credentials nor the CLI, so the Mac serves them.

`scripts/ai-usage-endpoint.py` runs on the Mac and answers one request:

```
GET /usage  (header X-Inkwell-Token: <token>)
{"title": "AI usage", "lines": [["Codex week", "0% left, Dec 19"], ...]}
```

It runs `codexbar usage --format json` at most once a minute and caches the
result. The default port is 8787; the token lives in
`~/.config/inkwell/ai-usage-token` (0600).

On the Mac it runs as a LaunchAgent
`~/Library/LaunchAgents/app.jellydn.inkwell-ai-usage.plist`
(`launchctl bootstrap gui/$(id -u) <plist>`), so it survives reboots. The
script finds `codexbar` in `/opt/homebrew/bin` even though a LaunchAgent does
not have that in `PATH`.

On the device:

```
ai_usage = http://192.168.1.38:8787/usage
ai_usage_token = <token>
```

`dashboard-lines.sh` asks for it with a 10 second timeout and prints the rows
above the reading lines; when the Mac is asleep or the token is wrong the request
fails quietly and the section falls back to `Reading & to-do`.

Check it from the device without touching the screen:

```sh
curl -s -H "X-Inkwell-Token: <token>" http://192.168.1.38:8787/usage
sh /mnt/us/linux/dashboard-lines.sh
/usr/local/bin/dashboard-fetch
tail -12 /mnt/us/linux/dashboard.cache
```

The endpoint binds all interfaces on the LAN and refuses requests without the
token. Stop it with
`launchctl bootout gui/$(id -u)/app.jellydn.inkwell-ai-usage`.
