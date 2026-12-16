/* todo: a checklist kept in /mnt/us/todo/todo.txt, one item per line as
 * "0<TAB>text" (open) or "1<TAB>text" (done), so it can also be read and edited
 * from a computer. Tap an item to tick it off, tap its x to delete it, "+ New
 * item" types a new one with the on-screen keyboard. Every change is saved at
 * once. */
#include "ui.h"
#include <sys/stat.h>

#define DIR_TODO "/mnt/us/todo"
#define FILE_TODO DIR_TODO "/todo.txt"
#define MAXITEMS 300
#define MAXLEN 200

typedef struct { char text[MAXLEN]; int done; } item;
static item items[MAXITEMS];
static int nitems, scroll;

static int nopen(void) {
    int n = 0;
    for (int i = 0; i < nitems; i++) n += !items[i].done;
    return n;
}

static void load_list(void) {
    nitems = 0;
    mkdir(DIR_TODO, 0755);
    FILE *f = fopen(FILE_TODO, "r");
    if (!f) return;
    char line[512];
    while (nitems < MAXITEMS && fgets(line, sizeof line, f)) {
        int n = strlen(line);
        while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = 0;
        if (!n) continue;
        item *t = &items[nitems];
        if (line[0] == '0' && line[1] == '\t') { t->done = 0; snprintf(t->text, MAXLEN, "%s", line + 2); }
        else if (line[0] == '1' && line[1] == '\t') { t->done = 1; snprintf(t->text, MAXLEN, "%s", line + 2); }
        else snprintf(t->text, MAXLEN, "%s", line);  /* a plain line counts as open */
        if (t->text[0]) nitems++;
    }
    fclose(f);
}

/* Atomically, so a crash or a flat battery mid-save keeps the old list. */
static int save_list(void) {
    FILE *f = save_begin(FILE_TODO);
    for (int i = 0; f && i < nitems; i++) fprintf(f, "%d\t%s\n", items[i].done, items[i].text);
    return save_end(f, FILE_TODO, 1);
}

/* ---- the list ------------------------------------------------------------------- */

#define LIST_Y 330
#define ROW_H 150
static rect new_btn, clear_btn;

static int rows_fit(void) { return (H - LIST_Y - 60) / ROW_H; }
static rect row_rect(int i) { return (rect){MARGIN, LIST_Y + i * ROW_H, W - 2 * MARGIN, ROW_H}; }
static rect del_rect(int i) { rect r = row_rect(i); return (rect){r.x + r.w - 100, r.y, 100, r.h}; }

static void draw_row(item *t, rect r) {
    int box = 56, by = r.y + (r.h - box) / 2;
    if (t->done) {
        rrect_fill(r.x + 4, by, box, box, 10, BLACK);
        line(r.x + 16, by + box / 2, r.x + 28, by + box - 18, 5, WHITE);
        line(r.x + 28, by + box - 18, r.x + box - 10, by + 16, 5, WHITE);
    } else {
        rrect_line(r.x + 4, by + 1.5f, box - 3, box - 3, 10, 3, BLACK);
    }
    char fit[MAXLEN + 8];
    int tx = r.x + 84, tw = r.w - 84 - 110;
    text_fit(t->done ? &f_ui : &f_serif_bold, t->done ? 38 : 46, t->text, tw, fit, sizeof fit);
    int end = text(t->done ? &f_ui : &f_serif_bold, t->done ? 38 : 46, tx, r.y + (t->done ? 52 : 44),
                   fit, t->done ? 0x80 : BLACK);
    if (t->done) fill(tx, r.y + 68, end - tx, 2, 0x80);  /* struck through */
    /* the delete cross */
    int cx = r.x + r.w - 50, cy = r.y + r.h / 2;
    line(cx - 14, cy - 14, cx + 14, cy + 14, 4, 0x90);
    line(cx - 14, cy + 14, cx + 14, cy - 14, 4, 0x90);
    fill(r.x, r.y + r.h - 2, r.w, 2, 0xC0);
}

static rect more_btn;

static void draw_list(void) {
    header("Todo");
    new_btn = (rect){MARGIN, 190, 320, 100};
    pill(new_btn, "+ New item", 1);
    clear_btn = (rect){0, 0, 0, 0};
    char count[64];
    int ndone = nitems - nopen();
    snprintf(count, sizeof count, "%d open", nopen());
    if (ndone) {
        clear_btn = (rect){W - MARGIN - 260, 190, 260, 100};
        pill(clear_btn, "Clear done", 0);
        snprintf(count, sizeof count, "%d open · %d done", nopen(), ndone);
    }
    text_right(&f_ui, 34, W - MARGIN, 230, count, 0x60);
    if (!nitems) {
        icon_page(W / 2, 640, 260);
        text_center(&f_serif_italic, 60, W / 2, 820, "Nothing to do", 0x30);
        text_center(&f_ui, 34, W / 2, 910, "Items are saved in /todo/todo.txt", 0x70);
    }
    int fit = rows_fit();
    for (int i = 0; i < fit && scroll + i < nitems; i++) draw_row(&items[scroll + i], row_rect(i));
    more_btn = (rect){0, 0, 0, 0};
    if (nitems > fit) {
        more_btn = (rect){W / 2 - 160, H - 120, 320, 84};
        pill(more_btn, scroll + fit < nitems ? "More" : "Back to top", 0);
    }
    flip();
}

/* Redraws one row in place, for a tick that does not need the whole page. */
static void redraw_row(int i) {
    rect r = row_rect(i);
    fill(r.x, r.y, r.w, r.h, WHITE);
    draw_row(&items[scroll + i], r);
    refresh(r.x, r.y, r.w, r.h, WF_GL16, 0, 0);
}

int main(void) {
    if (fb_open() || fonts_load()) return 1;
    input_open();
    load_list();
    draw_list();
    for (;;) {
        event e = input_wait(-1);
        if (e.type == EV_POWER) return 0;
        int fit = rows_fit();
        if (e.type == EV_DOWN) {
            if (hit(back_btn, e.x, e.y)) press_on(back_btn);
            else if (hit(new_btn, e.x, e.y)) press_on(new_btn);
            else if (clear_btn.w && hit(clear_btn, e.x, e.y)) press_on(clear_btn);
            else if (more_btn.w && hit(more_btn, e.x, e.y)) press_on(more_btn);
            else
                for (int i = 0; i < fit && scroll + i < nitems; i++)
                    if (hit(row_rect(i), e.x, e.y)) { press_on(hit(del_rect(i), e.x, e.y) ? del_rect(i) : row_rect(i)); break; }
            continue;
        }
        if (e.type != EV_TAP) continue;
        press_forget();
        if (hit(back_btn, e.x, e.y)) return 0;
        if (hit(new_btn, e.x, e.y)) {
            char buf[MAXLEN] = "";
            if (text_entry("New item", "What needs doing?", buf, sizeof buf, 0) && buf[0] && nitems < MAXITEMS) {
                snprintf(items[nitems].text, MAXLEN, "%s", buf);
                items[nitems].done = 0;
                nitems++;
                save_list();
                scroll = 0;
            }
            draw_list();
            continue;
        }
        if (clear_btn.w && hit(clear_btn, e.x, e.y)) {
            int k = 0;
            for (int i = 0; i < nitems; i++) if (!items[i].done) items[k++] = items[i];
            nitems = k;
            save_list();
            draw_list();
            continue;
        }
        if (more_btn.w && hit(more_btn, e.x, e.y)) {
            scroll = scroll + fit < nitems ? scroll + fit : 0;
            draw_list();
            continue;
        }
        int acted = 0;
        for (int i = 0; i < fit && scroll + i < nitems; i++) {
            if (hit(del_rect(i), e.x, e.y)) {
                for (int j = scroll + i; j < nitems - 1; j++) items[j] = items[j + 1];
                nitems--;
                save_list();
                acted = 1;
                break;
            }
            if (hit(row_rect(i), e.x, e.y)) {
                items[scroll + i].done = !items[scroll + i].done;
                save_list();
                redraw_row(i);
                acted = 1;
                break;
            }
        }
        if (acted) {
            /* the counters and the Clear done pill may have changed */
            draw_list();
            continue;
        }
        press_off();
    }
}
