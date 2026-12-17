# Dashboard

![Dashboard: weather, calendar, AI usage, reading and to-do](images/dashboard.png)

The Dashboard app shows the weather, the next days, the calendar events, and a
section of labelled lines. The app draws the lines only when
`dashboard.conf` has a `server =` entry; `dashboard-fetch` fills them.

## Why the to-do lines were invisible

The cache already held them (`srvtitle`, `line …`) but the screen did not: the
app's `has_server` flag, set by the `server =` key in `dashboard.conf`, gates
the whole section (`src/ui/dashboard.c`, `server_height()`). The example config
ships with `server` commented out, so a device that computes its own lines
never showed them.

Fix, applied here:

```
# dashboard.conf
server = local
```

`dashboard-fetch` ignores a base that is not an `http` URL, so `local` costs no
request (patch: [../scripts/dashboard-ai-usage.patch](../scripts/dashboard-ai-usage.patch)).
Reopen the Dashboard after changing the file; it reads the config at start.

## Reading and to-do lines

From `scripts/dashboard-reading-stats.patch`, applied to the device:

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

`dashboard-fetch` asks for it with a short timeout and appends the rows above
the reading lines; when the Mac is asleep or the token is wrong the request
fails quietly and the section falls back to `Reading & to-do`.

Check it from the device without touching the screen:

```sh
curl -s -H "X-Inkwell-Token: <token>" http://192.168.1.38:8787/usage
/usr/local/bin/dashboard-fetch
tail -12 /mnt/us/linux/dashboard.cache
```

The endpoint binds all interfaces on the LAN and refuses requests without the
token. Stop it with
`launchctl bootout gui/$(id -u)/app.jellydn.inkwell-ai-usage`.
