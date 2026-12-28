#!/bin/sh
# Dashboard lines for this Kindle: AI usage from the Mac, then reading and
# to-do. Copy it to linux/dashboard-lines.sh on the Kindle's drive; Inkwell's
# dashboard-fetch runs it at each fetch (pragyaangaur/inkwell, the
# dashboard-lines.sh hook). It replaces two patches to dashboard-fetch,
# which an update over Wi-Fi undid.
#
# AI usage is optional: set these two in linux/dashboard.conf.
#   ai_usage = http://192.168.1.38:8787/usage
#   ai_usage_token = <token from ~/.config/inkwell/ai-usage-token on the Mac>
exec python3 -I - <<'PY'
import json, os, re, urllib.request

CONF = "/mnt/us/linux/dashboard.conf"
READER_DIR = "/mnt/us/linux/reader"
TODO_FILE = "/mnt/us/todo/todo.txt"


def clean(s):
    return re.sub(r"[\t\r\n]+", " ", str(s)).strip()


def conf():
    c = {}
    try:
        with open(CONF, encoding="utf-8", errors="replace") as f:
            for line in f:
                line = line.strip()
                if line and not line.startswith("#") and "=" in line:
                    k, v = (s.strip() for s in line.split("=", 1))
                    c[k.lower()] = v
    except OSError:
        pass
    return c


def ai_usage(c):
    """Rows from scripts/ai-usage-endpoint.py on the Mac; none when it is
    asleep, unset or the token is wrong."""
    if not c.get("ai_usage"):
        return []
    try:
        req = urllib.request.Request(c["ai_usage"], headers={"X-Inkwell-Token": c.get("ai_usage_token", "")})
        with urllib.request.urlopen(req, timeout=10) as r:
            data = json.loads(r.read())
    except Exception:
        return []
    return [[clean(a)[:38], clean(b)[:40]] for a, b in
            (i for i in (data.get("lines") or [])[:8] if isinstance(i, list) and len(i) == 2)]


def reading():
    """Books' state files (path, title, page, pages, opened) and the open
    items of the Todo app."""
    rows, books = [], []
    try:
        names = [n for n in os.listdir(READER_DIR) if n.endswith(".txt")]
    except OSError:
        names = []
    for name in names:
        st = {}
        try:
            with open(os.path.join(READER_DIR, name), encoding="utf-8", errors="replace") as f:
                for raw in f:
                    k, _, v = raw.rstrip("\n").partition(" ")
                    if k in ("path", "title", "page", "pages", "opened"):
                        st[k] = v
        except OSError:
            continue
        if st.get("path"):
            books.append(st)
    if books:
        last = max(books, key=lambda b: int(b.get("opened", 0) or 0))
        rows.append(["Last book", clean(last.get("title") or os.path.basename(last["path"]))[:60]])
        page, pages = int(last.get("page", 0) or 0), int(last.get("pages", 0) or 0)
        if pages > 0:
            rows.append(["Progress", "%d of %d (%d%%)" % (page + 1, pages, round(100.0 * (page + 1) / pages))])
        rows.append(["Books opened", str(len(books))])
    todo = []
    try:
        with open(TODO_FILE, encoding="utf-8", errors="replace") as f:
            todo = [l.rstrip("\n")[2:] for l in f if l.startswith("0\t") and l.rstrip("\n")[2:]]
    except OSError:
        pass
    rows.append(["To do", "%d open" % len(todo)])
    rows += [["• " + clean(t)[:40], ""] for t in todo[:5]]
    return rows


ai = ai_usage(conf())
print("srvtitle\t" + ("AI usage & reading" if ai else "Reading & to-do"))
for label, value in (ai + reading())[:16]:
    print("line\t%s\t%s" % (label, value))
PY
