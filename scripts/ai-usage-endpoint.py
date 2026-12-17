#!/usr/bin/env python3
"""Serve CodexBar's AI usage as the few lines the Kindle's Dashboard shows.

  scripts/ai-usage-endpoint.py --token-file ~/.config/inkwell/ai-usage-token

GET /usage, with the header X-Inkwell-Token set to the token, answers:

  {"title": "AI usage", "lines": [["Codex week", "0% left, Dec 19"], ...]}

The Dashboard on the Kindle reads the same shape from any server of yours
(`server =` in dashboard.conf); `dashboard-fetch` also calls this URL directly
(`ai_usage =`), so the section appears next to the reading and to-do lines.

Only the standard library is used. The CodexBar CLI is run at most once a
minute and its answer is cached, so the server costs nothing while nobody
asks.
"""

import argparse
import datetime
import json
import os
import shutil
import subprocess
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

CACHE_SECONDS = 60
CODEXBAR = os.environ.get("CODEXBAR_BIN") or shutil.which("codexbar") or "/opt/homebrew/bin/codexbar"
WANTED = [
    # provider, window key, label
    ("codex", "secondary", "Codex week"),
    ("claude", "primary", "Claude 5h"),
    ("claude", "secondary", "Claude week"),
    ("clinepass", "secondary", "ClinePass week"),
    ("opencodego", "tertiary", "OpenCode month"),
    ("commandcode", "secondary", "Command Code week"),
]

_lock = threading.Lock()
_cache = {"at": 0.0, "payload": None, "refreshing": False}


def codexbar_rows(now):
    """Runs the CLI and turns its JSON into (label, value) rows."""
    try:
        out = subprocess.run(
            [CODEXBAR, "usage", "--format", "json"],
            capture_output=True,
            timeout=45,
        ).stdout
        data = json.loads(out or b"[]")
    except Exception:
        return []
    by_provider = {}
    for item in data:
        if isinstance(item, dict) and item.get("usage"):
            by_provider[item.get("provider")] = item["usage"]

    rows = []
    for provider, window, label in WANTED:
        usage = by_provider.get(provider)
        if not usage:
            continue
        win = usage.get(window)
        if not isinstance(win, dict) or win.get("usedPercent") is None:
            continue
        left = max(0, min(100, 100 - int(round(win["usedPercent"]))))
        reset = win.get("resetsAt") or ""
        try:
            when = datetime.datetime.fromisoformat(reset.replace("Z", "+00:00"))
            reset = when.astimezone().strftime("%b %d").replace(" 0", " ")
        except Exception:
            reset = ""
        rows.append([label, "%d%% left%s" % (left, ", " + reset if reset else "")])
    return rows


def refresh():
    """Runs CodexBar once, outside the lock; a slow call must not stall readers."""
    try:
        rows = codexbar_rows(time.time())
    except Exception:
        rows = []
    with _lock:
        if rows or not _cache["payload"]:
            _cache.update(at=time.time(), payload={"title": "AI usage", "lines": rows})
        _cache["refreshing"] = False


def stale():
    with _lock:
        return _cache["payload"] is None or time.time() - _cache["at"] >= CACHE_SECONDS


def payload(force=False):
    """Answers at once from the cache; a stale cache is refreshed in the
    background, so a slow CodexBar run cannot make the Kindle wait."""
    if force:
        with _lock:
            _cache["refreshing"] = True
        refresh()
        with _lock:
            return _cache["payload"] or {"title": "AI usage", "lines": []}
    with _lock:
        cached = _cache["payload"]
        refresh_needed = _cache["payload"] is None or time.time() - _cache["at"] >= CACHE_SECONDS
        if refresh_needed and not _cache["refreshing"]:
            _cache["refreshing"] = True
            start = True
        else:
            start = False
    if start:
        threading.Thread(target=refresh, daemon=True).start()
    if cached is None:
        # Nothing yet: the first caller waits once, then the cache is warm.
        deadline = time.time() + 30
        while time.time() < deadline:
            with _lock:
                if _cache["payload"] is not None:
                    return _cache["payload"]
            time.sleep(0.2)
        return {"title": "AI usage", "lines": []}
    return cached


class Handler(BaseHTTPRequestHandler):
    token = ""

    def do_GET(self):
        if self.path.split("?")[0] not in ("/usage", "/kindle"):
            self.send_error(404)
            return
        if self.headers.get("X-Inkwell-Token", "") != self.token:
            self.send_error(403, "wrong token")
            return
        body = json.dumps(
            payload(force=self.path.startswith("/usage?refresh"))
        ).encode()
        self.send_response(200)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def log_message(self, fmt, *args):
        pass


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port", type=int, default=8787)
    ap.add_argument(
        "--token-file", default=os.path.expanduser("~/.config/inkwell/ai-usage-token")
    )
    args = ap.parse_args()
    with open(args.token_file) as f:
        Handler.token = f.read().strip()
    if not Handler.token:
        raise SystemExit("empty token file")
    server = ThreadingHTTPServer(("0.0.0.0", args.port), Handler)
    print("ai-usage-endpoint on :%d" % args.port, flush=True)
    server.serve_forever()


if __name__ == "__main__":
    main()
