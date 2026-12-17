/* library: the BookOrbit catalogue on the Kindle. Fetches the OPDS feed over
 * Wi-Fi, lists titles, and downloads a book straight into /mnt/us/documents,
 * then opens it in Books. Files already downloaded are marked and reopen
 * offline. Config lives in /mnt/us/linux/library.conf:
 *
 *   server = http://192.168.1.38:8765
 *   user   = kindle
 *   pass   = ...
 *
 * OPDS lives under /api/v1/opds and uses its own user (BookOrbit settings,
 * OPDS users), not the web login. Run "library --check" over SSH to test the
 * feed and parser without touching the screen. */
#include "ui.h"
#include <ctype.h>
#include <strings.h>
#include <signal.h>
#include <sys/wait.h>

#define LDIR "/mnt/us/library"
#define CAT LDIR "/catalog.tsv"
#define HAVE LDIR "/have.tsv"
#define XML "/tmp/inkwell-library.xml"
#define CONF "/mnt/us/linux/library.conf"
#define DOCS "/mnt/us/documents"
#define PSIZE 50

typedef struct { char id[32], title[300], author[200], href[1024], type[48]; } book;
static book list[400];
static int nbooks, total, page = 1, top;
static char query[120];

static char server[256] = "http://192.168.1.38:8765";
static char user[64] = "kindle";
static char pass[128];

typedef struct { char id[32], path[300]; } have_t;
static have_t have[400];
static int nhave;

/* ---- config and the downloaded list ------------------------------------------------ */

static char *trim(char *s) {
    while (*s == ' ' || *s == '\t') s++;
    char *e = s + strlen(s);
    while (e > s && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\n' || e[-1] == '\r')) *--e = 0;
    return s;
}

static void load_conf(void) {
    FILE *f = fopen(CONF, "r");
    if (!f) return;
    char line[400];
    while (fgets(line, sizeof line, f)) {
        char *eq = strchr(line, '=');
        if (!eq) continue;
        *eq = 0;
        char *k = trim(line), *v = trim(eq + 1);
        if (!strcmp(k, "server")) snprintf(server, sizeof server, "%s", v);
        else if (!strcmp(k, "user")) snprintf(user, sizeof user, "%s", v);
        else if (!strcmp(k, "pass")) snprintf(pass, sizeof pass, "%s", v);
    }
    fclose(f);
    size_t n = strlen(server);
    while (n && server[n - 1] == '/') server[--n] = 0;
}

static void load_have(void) {
    char line[400];
    nhave = 0;
    FILE *f = fopen(HAVE, "r");
    while (f && fgets(line, sizeof line, f) && nhave < 400) {
        line[strcspn(line, "\n")] = 0;
        char *t = strchr(line, '\t');
        if (!t) continue;
        *t++ = 0;
        snprintf(have[nhave].id, sizeof have[nhave].id, "%s", line);
        snprintf(have[nhave].path, sizeof have[nhave].path, "%s", t);
        nhave++;
    }
    if (f) fclose(f);
}

static void save_have(void) {
    mkdir(LDIR, 0755);
    FILE *f = fopen(HAVE ".new", "w");
    if (!f) return;
    for (int i = 0; i < nhave; i++) fprintf(f, "%s\t%s\n", have[i].id, have[i].path);
    fclose(f);
    rename(HAVE ".new", HAVE);
}

static const char *have_path(const char *id) {
    for (int i = 0; i < nhave; i++)
        if (!strcmp(have[i].id, id)) {
            struct stat sb;
            if (stat(have[i].path, &sb) == 0 && sb.st_size > 0) return have[i].path;
        }
    return 0;
}

static void remember(const char *id, const char *path) {
    for (int i = 0; i < nhave; i++)
        if (!strcmp(have[i].id, id)) { snprintf(have[i].path, sizeof have[i].path, "%s", path); save_have(); return; }
    if (nhave < 400) {
        snprintf(have[nhave].id, sizeof have[nhave].id, "%s", id);
        snprintf(have[nhave].path, sizeof have[nhave].path, "%s", path);
        nhave++;
        save_have();
    }
}

/* ---- the catalogue cache ------------------------------------------------------------ */

static void load_cache(void) {
    char line[1800];
    nbooks = 0;
    FILE *f = fopen(CAT, "r");
    while (f && fgets(line, sizeof line, f) && nbooks < 400) {
        line[strcspn(line, "\n")] = 0;
        char *t[5] = {line, 0, 0, 0, 0};
        for (int i = 1; i < 5; i++) { t[i] = t[i - 1] ? strchr(t[i - 1], '\t') : 0; if (t[i]) *t[i]++ = 0; }
        if (!t[4]) continue;
        snprintf(list[nbooks].id, sizeof list[nbooks].id, "%s", t[0]);
        snprintf(list[nbooks].title, sizeof list[nbooks].title, "%s", t[1]);
        snprintf(list[nbooks].author, sizeof list[nbooks].author, "%s", t[2]);
        snprintf(list[nbooks].href, sizeof list[nbooks].href, "%s", t[3]);
        snprintf(list[nbooks].type, sizeof list[nbooks].type, "%s", t[4]);
        nbooks++;
    }
    if (f) fclose(f);
}

static void save_cache(void) {
    mkdir(LDIR, 0755);
    FILE *f = fopen(CAT ".new", "w");
    if (!f) return;
    for (int i = 0; i < nbooks; i++)
        fprintf(f, "%s\t%s\t%s\t%s\t%s\n", list[i].id, list[i].title, list[i].author, list[i].href, list[i].type);
    fclose(f);
    rename(CAT ".new", CAT);
}

/* ---- talking to BookOrbit ------------------------------------------------------------ */

/* curl -u needs "user:pass" as one argument, built here. */
static int fetch(const char *url) {
    char auth[200];
    snprintf(auth, sizeof auth, "%s:%s", user, pass);
    pid_t pid = fork();
    if (pid == 0) {
        int null = open("/dev/null", O_WRONLY);
        dup2(null, 1);
        dup2(null, 2);
        execlp("curl", "curl", "-sfL", "--max-time", "90", "-u", auth, "-o", XML, url, (char *)0);
        _exit(127);
    }
    if (pid < 0) return -1;
    int st = 0;
    if (waitpid(pid, &st, 0) < 0) return -1;
    return WIFEXITED(st) ? WEXITSTATUS(st) : -1;
}

static int curl_book(const char *url, const char *out) {
    char auth[200];
    snprintf(auth, sizeof auth, "%s:%s", user, pass);
    pid_t pid = fork();
    if (pid == 0) {
        int null = open("/dev/null", O_WRONLY);
        dup2(null, 1);
        dup2(null, 2);
        execlp("curl", "curl", "-sfL", "--max-time", "300", "-u", auth, "-o", out, url, (char *)0);
        _exit(127);
    }
    if (pid < 0) return -1;
    int st = 0;
    long shown = -1;
    for (;;) {
        pid_t r = waitpid(pid, &st, WNOHANG);
        if (r == pid) break;
        struct stat sb;
        long kb = stat(out, &sb) == 0 ? (long)(sb.st_size / 1024) : 0;
        if (kb / 500 != shown) {
            char msg[80];
            shown = kb / 500;
            if (kb >= 500) snprintf(msg, sizeof msg, "Downloading %.1f MB", kb / 1024.0);
            else snprintf(msg, sizeof msg, "Downloading");
            toast(msg);
        }
        usleep(300000);
    }
    return WIFEXITED(st) ? WEXITSTATUS(st) : -1;
}

/* ---- XML helpers (an OPDS feed is small and regular) --------------------------------- */

static void plain(const char *s, const char *e, char *out, int n) {
    int k = 0, space = 0;
    while (s < e && k < n - 4) {
        if (*s == '&') {
            const char *names[] = {"&amp;", "&lt;", "&gt;", "&quot;", "&apos;", "&#39;"}, chars[] = "&<>\"''";
            int done = 0;
            for (int i = 0; i < 6 && !done; i++)
                if ((size_t)(e - s) >= strlen(names[i]) && !strncmp(s, names[i], strlen(names[i]))) {
                    out[k++] = chars[i];
                    s += strlen(names[i]);
                    done = 1;
                }
            if (done) { space = 0; continue; }
        }
        if (isspace((unsigned char)*s)) { if (!space && k) out[k++] = ' '; space = 1; s++; continue; }
        space = 0;
        out[k++] = *s++;
    }
    while (k && out[k - 1] == ' ') k--;
    out[k] = 0;
}

static const char *tag(const char *p, const char *name, char *out, int n) {
    char open[32], close[32];
    snprintf(open, sizeof open, "<%s", name);
    snprintf(close, sizeof close, "</%s>", name);
    const char *a = strstr(p, open);
    if (!a) return 0;
    a = strchr(a, '>');
    if (!a) return 0;
    a++;
    const char *b = strstr(a, close);
    if (!b) return 0;
    plain(a, b, out, n);
    return b + strlen(close);
}

/* The value of an attribute inside one tag, e.g. href="...". */
static int attr(const char *tagstart, const char *tagend, const char *name, char *out, int n) {
    char pat[32];
    snprintf(pat, sizeof pat, "%s=\"", name);
    const char *a = tagstart;
    for (;;) {
        a = strstr(a, pat);
        if (!a || a >= tagend) return -1;
        a += strlen(pat);
        const char *b = strchr(a, '"');
        if (!b || b > tagend) return -1;
        plain(a, b, out, n);
        return 0;
    }
}

/* First EPUB acquisition link in the entry, else any acquisition link. */
static int acquisition(const char *e, char *href, int hn, char *type, int tn) {
    char h2[1024], t2[64];
    int any = 0;
    const char *q = e;
    while ((q = strstr(q, "<link"))) {
        const char *gt = strchr(q, '>');
        if (!gt) break;
        if (!attr(q, gt, "rel", t2, sizeof t2) && strstr(t2, "acquisition")) {
            if (!attr(q, gt, "href", h2, sizeof h2)) {
                char ty[64] = "";
                attr(q, gt, "type", ty, sizeof ty);
                if (!any) { snprintf(href, hn, "%s", h2); snprintf(type, tn, "%s", ty); any = 1; }
                if (strstr(ty, "epub") || strstr(ty, "pdf")) {
                    snprintf(href, hn, "%s", h2);
                    snprintf(type, tn, "%s", ty);
                    return 0;
                }
            }
        }
        q = gt;
    }
    return any ? 0 : -1;
}

static void number_id(const char *raw, char *out, int n) {
    const char *c = strrchr(raw, ':');
    snprintf(out, n, "%s", c ? c + 1 : raw);
}

/* Fills list[] from the fetched feed. Returns the number of entries. */
static int parse_feed(char *xml) {
    char total_s[32] = "";
    if (tag(xml, "opensearch:totalResults", total_s, sizeof total_s)) total = atoi(total_s);
    nbooks = 0;
    const char *p = xml;
    while ((p = strstr(p, "<entry")) && nbooks < 400) {
        const char *end = strstr(p, "</entry>");
        if (!end) break;
        char saved = *(char *)end;
        *(char *)end = 0; /* bound every search below to this entry */
        book *b = &list[nbooks];
        memset(b, 0, sizeof *b);
        char rawid[64] = "";
        tag(p, "id", rawid, sizeof rawid);
        number_id(rawid, b->id, sizeof b->id);
        tag(p, "title", b->title, sizeof b->title);
        tag(p, "name", b->author, sizeof b->author);
        if (b->id[0] && b->title[0] && !acquisition(p, b->href, sizeof b->href, b->type, sizeof b->type)) nbooks++;
        *(char *)end = saved;
        p = end + 8;
    }
    return nbooks;
}

static void url_encode(const char *in, char *out, int n) {
    int k = 0;
    for (; *in && k < n - 4; in++) {
        unsigned char c = (unsigned char)*in;
        if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') out[k++] = (char)c;
        else k += snprintf(out + k, n - k, "%%%02X", c);
    }
    out[k] = 0;
}

/* Fetches one page of the catalogue. 0 on success. */
static int fetch_page(void) {
    char url[600], q[400] = "";
    if (query[0]) {
        char enc[300];
        url_encode(query, enc, sizeof enc);
        snprintf(q, sizeof q, "&q=%s", enc);
    }
    snprintf(url, sizeof url, "%s/api/v1/opds/catalog?page=%d&size=%d%s", server, page, PSIZE, q);
    unlink(XML);
    if (fetch(url)) return -1;
    FILE *f = fopen(XML, "r");
    if (!f) return -1;
    static char xml[2 << 20];
    size_t n = fread(xml, 1, sizeof xml - 1, f);
    fclose(f);
    xml[n] = 0;
    if (!strstr(xml, "<feed")) return -2;
    if (!parse_feed(xml)) return -3;
    save_cache();
    return 0;
}

/* ---- drawing ----------------------------------------------------------------------- */

typedef struct { font *f; int px, x, y, lh, max, ink; int lines; } wrapctx;
static void wrap_line(const char *s, int n, void *v) {
    wrapctx *c = v;
    if (c->lines >= c->max) return;
    char b[600];
    n = n < 599 ? n : 599;
    memcpy(b, s, n);
    b[n] = 0;
    if (c->lines == c->max - 1 && s[n] && s[n + 1]) {
        char fit[620];
        snprintf(fit, sizeof fit, "%s ...", b);
        snprintf(b, sizeof b, "%s", fit);
    }
    text(c->f, c->px, c->x, c->y + c->lines * c->lh, b, (unsigned char)c->ink);
    c->lines++;
}
static int wrapped(font *f, int px, int x, int y, int w, int lh, int max, const char *t, int ink) {
    wrapctx c = {f, px, x, y, lh, max, ink, 0};
    text_wrap(f, px, t, w, wrap_line, &c);
    return y + c.lines * lh;
}

static const rect entry_r = {MARGIN, 190, 1072 - 2 * MARGIN, 120};
#define LIST_Y 400
#define ROW_H 132

static int per_page(void) { return (H - LIST_Y - 150) / ROW_H; }

static rect prev_rect(void) { rect r = {MARGIN, H - 120, 240, 90}; return r; }
static rect refr_rect(void) { rect r = {MARGIN + 270, H - 120, 260, 90}; return r; }
static rect next_rect(void) { rect r = {W - MARGIN - 240, H - 120, 240, 90}; return r; }

static void draw_main(void) {
    header("Library");
    rrect_fill(entry_r.x, entry_r.y, entry_r.w, entry_r.h, 24, 0xF0);
    rrect_line(entry_r.x + 1.5f, entry_r.y + 1.5f, entry_r.w - 3, entry_r.h - 3, 23, 3, BLACK);
    text(&f_ui, 40, entry_r.x + 34, entry_r.y + 36, query[0] ? query : "Search the library", query[0] ? BLACK : 0x70);

    char head[160];
    if (total) snprintf(head, sizeof head, "%d book%s in BookOrbit, page %d of %d", total, total == 1 ? "" : "s", page, (total + PSIZE - 1) / PSIZE);
    else snprintf(head, sizeof head, "%s", query[0] ? "Nothing matched." : "No catalogue yet. Tap Refresh.");
    text(&f_ui_bold, 30, MARGIN, LIST_Y - 60, head, 0x40);

    int per = per_page();
    for (int i = top; i < nbooks && i < top + per; i++) {
        book *b = &list[i];
        int y = LIST_Y + (i - top) * ROW_H;
        char fit[420], au[220];
        text_fit(&f_serif_bold, 40, b->title, W - 2 * MARGIN - 60, fit, sizeof fit);
        text(&f_serif_bold, 40, MARGIN, y + 14, fit, BLACK);
        if (b->author[0]) {
            text_fit(&f_ui, 26, b->author, W - 2 * MARGIN - 60, au, sizeof au);
            text(&f_ui, 26, MARGIN, y + 74, au, 0x50);
        }
        if (have_path(b->id)) text_right(&f_ui_bold, 30, W - MARGIN, y + 66, "on device", 0x50);
        fill(MARGIN, y + ROW_H - 2, W - 2 * MARGIN, 1, 0xB0);
    }
    if (page > 1) pill(prev_rect(), "Previous", 0);
    pill(refr_rect(), "Refresh", 0);
    if (page * PSIZE < total) pill(next_rect(), "Next", 0);
}

/* ---- one book ---------------------------------------------------------------------- */

static void safe_title(const char *in, char *out, int n) {
    int k = 0;
    for (const char *c = in; *c && k < n - 6; c++) {
        unsigned char ch = (unsigned char)*c;
        if (isalnum(ch) || ch == ' ' || ch == '-' || ch == '_' || ch == '.' || ch == ',' || ch == '\'') out[k++] = (char)ch;
        else if (ch == '&' || ch == '/') out[k++] = ' ';
    }
    while (k && out[k - 1] == ' ') k--;
    out[k] = 0;
    if (!k) snprintf(out, n, "book");
}

static void ext_for(const char *type, char *out, int n) {
    if (strstr(type, "epub")) snprintf(out, n, "epub");
    else if (strstr(type, "pdf")) snprintf(out, n, "pdf");
    else snprintf(out, n, "epub");
}

static void open_in_books(const char *path, const char *title) {
    wait_last_update();
    pid_t pid = fork();
    if (pid == 0) { execl("/usr/local/bin/books", "books", path, title, (char *)0); _exit(127); }
    if (pid > 0) waitpid(pid, 0, 0);
    input_drain();
    screen_taken_back();
}

static void detail(book *b) {
    const char *haveit = have_path(b->id);
    char path[400] = "";
    if (haveit) snprintf(path, sizeof path, "%s", haveit);
    else {
        char name[300], ext[16];
        safe_title(b->title, name, sizeof name);
        ext_for(b->type, ext, sizeof ext);
        snprintf(path, sizeof path, DOCS "/%s.%s", name, ext);
    }
    for (;;) {
        rect main_b = {MARGIN, H - 140, 440, 100}, side_b = {W - MARGIN - 400, H - 140, 400, 100};
        header("Library");
        int y = wrapped(&f_serif_bold, 54, MARGIN, 200, W - 2 * MARGIN, 62, 4, b->title, BLACK) + 20;
        if (b->author[0]) y = wrapped(&f_ui, 32, MARGIN, y, W - 2 * MARGIN, 42, 2, b->author, 0x30) + 12;
        text(&f_ui, 28, MARGIN, y, haveit ? "Downloaded, on this Kindle." : "From BookOrbit over Wi-Fi. Tap Download.", 0x60);
        pill(main_b, haveit ? "Read" : "Download and read", 1);
        pill(side_b, "Back", 0);
        flip();
        for (;;) {
            event e = input_wait(-1);
            if (e.type == EV_POWER) { sleep_now(); continue; }
            if (e.type == EV_DOWN) {
                if (hit(back_btn, e.x, e.y)) press_on(back_btn);
                else if (hit(main_b, e.x, e.y)) press_on(main_b);
                else if (hit(side_b, e.x, e.y)) press_on(side_b);
                continue;
            }
            if (e.type != EV_TAP) continue;
            press_forget();
            if (hit(back_btn, e.x, e.y) || hit(side_b, e.x, e.y)) return;
            if (hit(main_b, e.x, e.y)) {
                if (!have_path(b->id)) {
                    char url[1400], part[420];
                    if (strncmp(b->href, "http", 4)) snprintf(url, sizeof url, "%s%s", server, b->href);
                    else snprintf(url, sizeof url, "%s", b->href);
                    snprintf(part, sizeof part, "%s.part", path);
                    unlink(part);
                    if (curl_book(url, part)) {
                        unlink(part);
                        toast("The download failed. Is Wi-Fi on?");
                        sleep(2);
                        break;
                    }
                    rename(part, path);
                    remember(b->id, path);
                }
                open_in_books(path, b->title);
                break;
            }
            press_off();
        }
    }
}

/* ---- headless check (SSH: library --check) ----------------------------------------- */

static int check(void) {
    if (fetch_page()) { fprintf(stderr, "fetch failed (server %s, user %s)\n", server, user); return 1; }
    printf("server=%s pagesize=%d total=%d entries=%d\n", server, PSIZE, total, nbooks);
    for (int i = 0; i < nbooks && i < 5; i++)
        printf("%s | %s | %s | %s\n", list[i].id, list[i].title, list[i].author, have_path(list[i].id) ? "on-device" : "-");
    return 0;
}

int main(int argc, char **argv) {
    load_conf();
    load_have();
    load_cache();
    if (argc > 1 && !strcmp(argv[1], "--check")) return check();
    if (fb_open() || fonts_load()) return 1;
    input_open();
    signal(SIGPIPE, SIG_IGN);
    if (!nbooks) {
        toast("Fetching the catalogue...");
        if (fetch_page() && nbooks) toast("Offline, showing the saved catalogue.");
    }
    for (;;) {
        draw_main();
        flip();
        event e;
        for (;;) {
            e = input_wait(-1);
            if (e.type == EV_POWER) return 0;
            if (e.type == EV_DOWN) {
                if (hit(back_btn, e.x, e.y)) press_on(back_btn);
                else if (hit(entry_r, e.x, e.y)) press_on(entry_r);
                continue;
            }
            if (e.type == EV_TAP) break;
        }
        press_forget();
        if (hit(back_btn, e.x, e.y)) return 0;
        int per = per_page();
        if (hit(entry_r, e.x, e.y)) {
            char buf[120] = "";
            snprintf(buf, sizeof buf, "%s", query);
            if (!text_entry("Library", "Search title or author", buf, sizeof buf, 0)) continue;
            snprintf(query, sizeof query, "%s", buf);
            page = 1;
            top = 0;
            if (fetch_page()) { toast("BookOrbit did not answer. Is Wi-Fi on?"); sleep(2); }
            continue;
        }
        if (hit(refr_rect(), e.x, e.y)) {
            if (fetch_page()) { toast("BookOrbit did not answer. Is Wi-Fi on?"); sleep(2); }
            continue;
        }
        if (page > 1 && hit(prev_rect(), e.x, e.y)) {
            page--;
            top = 0;
            if (fetch_page()) { toast("Could not load that page."); sleep(2); }
            continue;
        }
        if (page * PSIZE < total && hit(next_rect(), e.x, e.y)) {
            page++;
            top = 0;
            if (fetch_page()) { toast("Could not load that page."); sleep(2); }
            continue;
        }
        if (e.y >= LIST_Y && e.y < LIST_Y + per * ROW_H) {
            int i = top + (e.y - LIST_Y) / ROW_H;
            if (i < nbooks) detail(&list[i]);
        }
    }
}
