// WinDS 95 - applications that live inside windows.
// File Manager and Notepad are read-only: they never write, rename or delete
// anything on the SD card. Settings is the only app that writes, and only to
// its own settings.cfg in /3ds/WinDS/.
#include "ui.h"
#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

typedef struct {
    char cwd[PATH_LEN];
    FsEntry entries[FM_MAX_ENTRIES];
    int count;
    int sel;                 /* row index, or -1 */
    int top;                 /* first visible row */
    int has_parent;
    int truncated;
    char msg[128];
    long msg_until;
    int drag_mode;           /* 0 none, 1 scrollbar thumb */
    int drag_y0, drag_top0;
} FileApp;

typedef struct {
    int page;
} SettingsApp;

typedef struct {
    char *buf;
    int len;
    int *lines;
    int nlines;
    int scroll;
    char err[128];
    int drag_mode;
    int drag_y0, drag_top0;
} NoteApp;

size_t apps_state_size(int type) {
    switch (type) {
    case APP_FILES: return sizeof(FileApp);
    case APP_SETTINGS: return sizeof(SettingsApp);
    case APP_NOTEPAD: return sizeof(NoteApp);
    default: return 0;
    }
}

/* ------------------------------------------------------------ small helpers */

static int ci_cmp(const char *a, const char *b) {
    for (;; a++, b++) {
        int ca = tolower((unsigned char)*a), cb = tolower((unsigned char)*b);
        if (ca != cb) return ca - cb;
        if (ca == 0) return 0;
    }
}

static const char *base_name(const char *path) {
    const char *s = strrchr(path, '/');
    return s ? s + 1 : path;
}

static void draw_check(Canvas *c, int x, int y, int on) {
    c_rect(c, x, y, 11, 11, C_WHITE);
    ui_bevel(c, x, y, 11, 11, 1);
    if (on) {
        c_line(c, x + 3, y + 5, x + 5, y + 7, C_BLACK);
        c_line(c, x + 5, y + 7, x + 8, y + 3, C_BLACK);
        c_line(c, x + 3, y + 6, x + 5, y + 8, C_BLACK);
        c_line(c, x + 5, y + 8, x + 9, y + 3, C_BLACK);
    }
}

static void sb_arrow(Canvas *c, int x, int y, int down) {
    ui_button(c, x, y, 11, 11, 0);
    for (int i = 0; i < 4; i++) {
        int half = 3 - i;
        int yy = down ? (y + 4 + i) : (y + 7 - i);
        c_rect(c, x + 5 - half, yy, half * 2 + 1, 1, C_BLACK);
    }
}

static void sb_track(Canvas *c, int x, int y, int h) {
    c_rect(c, x, y, 11, h, rgb565(232, 232, 232));
    for (int yy = y; yy < y + h; yy++)
        for (int xx = x; xx < x + 11; xx++)
            if (((xx + yy) & 1) == 0) c_px(c, xx, yy, C_WHITE);
}

static void sb_thumb(Canvas *c, int x, int y, int h) {
    c_rect(c, x, y, 11, h, C_FACE);
    ui_bevel(c, x, y, 11, h, 0);
}

/* ------------------------------------------------------------- file manager */

static int fm_is_root(const char *p) { return strcmp(p, WINDS_ROOT) == 0; }

static int cmp_entry(const void *pa, const void *pb) {
    const FsEntry *a = (const FsEntry *)pa, *b = (const FsEntry *)pb;
    if (a->is_dir != b->is_dir) return b->is_dir - a->is_dir;
    return ci_cmp(a->name, b->name);
}

static void fm_msg(Desktop *d, FileApp *a, const char *m) {
    snprintf(a->msg, sizeof a->msg, "%s", m);
    a->msg_until = d->now_ms + 4000;
    d->dirty = 1;
}

static void fm_title(Window *w, const FileApp *a) {
    if (fm_is_root(a->cwd)) {
        snprintf(w->title, TITLE_MAX, "File Manager - SD Card");
        return;
    }
    char tmp[PATH_LEN];
    snprintf(tmp, sizeof tmp, "%s", a->cwd);
    size_t n = strlen(tmp);
    while (n > 0 && tmp[n - 1] == '/') tmp[--n] = 0;
    snprintf(w->title, TITLE_MAX, "File Manager - %.44s", base_name(tmp));
}

static void fm_reload(Desktop *d, Window *w, FileApp *a) {
    a->count = 0;
    a->has_parent = !fm_is_root(a->cwd);
    a->truncated = 0;
    a->top = 0;
    DIR *dir = opendir(a->cwd);
    if (!dir) {
        fm_msg(d, a, "Cannot open this folder.");
        a->sel = a->has_parent ? 0 : -1;
        fm_title(w, a);
        return;
    }
    struct dirent *de;
    while ((de = readdir(dir)) != NULL) {
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
        if (a->count >= FM_MAX_ENTRIES) { a->truncated = 1; break; }
        FsEntry *e = &a->entries[a->count];
        size_t nl = strlen(de->d_name);
        if (nl >= sizeof e->name) nl = sizeof e->name - 1;
        memcpy(e->name, de->d_name, nl);
        e->name[nl] = 0;
        char full[PATH_LEN];
        snprintf(full, sizeof full, "%s%s", a->cwd, e->name);
        memcpy(e->path, full, sizeof e->path);
        e->is_dir = 0;
        e->size = 0;
        struct stat st;
        if (stat(e->path, &st) == 0) {
            e->is_dir = S_ISDIR(st.st_mode) ? 1 : 0;
            if (!e->is_dir && st.st_size > 0) e->size = (unsigned long long)st.st_size;
        }
        a->count++;
    }
    closedir(dir);
    if (a->count > 1) qsort(a->entries, (size_t)a->count, sizeof(FsEntry), cmp_entry);
    int rows = a->count + a->has_parent;
    a->sel = rows > 0 ? 0 : -1;
    fm_title(w, a);
}

static int is_text_name(const char *name) {
    const char *dot = strrchr(name, '.');
    if (!dot) return 0;
    static const char *exts[] = {
        ".txt", ".md", ".cfg", ".ini", ".log", ".json", ".yml", ".yaml", ".csv",
        ".c", ".h", ".rsf", ".sh", ".py", ".conf", ".xml", ".bat", ".ps1", NULL
    };
    for (int i = 0; exts[i]; i++) if (ci_cmp(dot, exts[i]) == 0) return 1;
    return 0;
}

static void fm_enter(Desktop *d, Window *w, FileApp *a, const char *name) {
    char next[PATH_LEN];
    int n = snprintf(next, sizeof next, "%s%s/", a->cwd, name);
    if (n <= 0 || (size_t)n >= sizeof a->cwd) { fm_msg(d, a, "Path is too long."); return; }
    snprintf(a->cwd, sizeof a->cwd, "%s", next);
    a->msg[0] = 0;
    a->msg_until = 0;
    fm_reload(d, w, a);
}

static void fm_go_up(Desktop *d, Window *w, FileApp *a) {
    if (fm_is_root(a->cwd)) { fm_msg(d, a, "You are at the top folder."); return; }
    char tmp[PATH_LEN];
    snprintf(tmp, sizeof tmp, "%s", a->cwd);
    size_t n = strlen(tmp);
    while (n > 0 && tmp[n - 1] == '/') tmp[--n] = 0;
    char *slash = strrchr(tmp, '/');
    if (!slash) return;
    char child[NAME_LEN];
    snprintf(child, sizeof child, "%s", slash + 1);
    slash[1] = 0;
    snprintf(a->cwd, sizeof a->cwd, "%s", tmp);
    a->msg[0] = 0;
    a->msg_until = 0;
    fm_reload(d, w, a);
    for (int i = 0; i < a->count; i++) {
        if (strcmp(a->entries[i].name, child) == 0) { a->sel = i + a->has_parent; break; }
    }
}

typedef struct {
    int iy, ih;
    int visible;
    int sb_x, sb_y, sb_h;
    int track_y, track_h, thumb_y, thumb_h;
    int has_scroll;
    int list_w;
} FmLayout;

static void fm_layout(const FileApp *a, int cx, int cy, int cw, int ch, FmLayout *L) {
    int list_y = cy + 16;
    int list_h = ch - 16 - 15;
    if (list_h < 26) list_h = 26;
    L->iy = list_y + 2;
    L->ih = list_h - 4;
    L->visible = L->ih / 13;
    if (L->visible < 1) L->visible = 1;
    L->sb_x = cx + cw - 2 - 11;
    L->sb_y = L->iy;
    L->sb_h = L->ih;
    L->track_y = L->sb_y + 11;
    L->track_h = L->sb_h - 22;
    if (L->track_h < 1) L->track_h = 1;
    int rows = a->count + a->has_parent;
    L->has_scroll = rows > L->visible;
    L->thumb_h = 14;
    L->thumb_y = L->track_y;
    if (L->has_scroll) {
        int th = L->track_h * L->visible / rows;
        if (th < 14) th = 14;
        if (th > L->track_h) th = L->track_h;
        int denom = rows - L->visible;
        int pos = denom > 0 ? a->top * (L->track_h - th) / denom : 0;
        L->thumb_h = th;
        L->thumb_y = L->track_y + pos;
    }
    L->list_w = L->sb_x - (cx + 2) - 1;
}

static void fm_scroll_to(Desktop *d, FileApp *a, int top, int visible) {
    int rows = a->count + a->has_parent;
    int max_top = rows - visible;
    if (max_top < 0) max_top = 0;
    if (top < 0) top = 0;
    if (top > max_top) top = max_top;
    if (top != a->top) { a->top = top; d->dirty = 1; }
}

static void fm_draw(Window *w, Desktop *d, Canvas *c, int cx, int cy, int cw, int ch) {
    FileApp *a = (FileApp *)w->state;
    FmLayout L;
    fm_layout(a, cx, cy, cw, ch, &L);
    uint16_t t, b, hi;
    theme_colors(d, &t, &b, &hi);
    (void)t; (void)b;

    c_rect(c, cx, cy, cw, ch, C_FACE);

    /* address bar */
    c_rect(c, cx, cy, cw, 15, C_WHITE);
    ui_bevel(c, cx, cy, cw, 15, 1);
    mini_icon(c, 0, cx + 3, cy + 2);
    c_text_clip(c, cx + 18, cy + 4, cw - 22, a->cwd, C_BLACK, 1);

    /* list */
    int list_y = cy + 16;
    int list_h = ch - 16 - 15;
    if (list_h < 26) list_h = 26;
    c_rect(c, cx, list_y, cw, list_h, C_WHITE);
    ui_bevel(c, cx, list_y, cw, list_h, 1);
    int rows = a->count + a->has_parent;
    if (rows == 0) c_text(c, cx + 8, L.iy + 6, "This folder is empty.", C_SHADOW, 1);

    for (int i = 0; i < L.visible; i++) {
        int row = a->top + i;
        if (row >= rows) break;
        int ry = L.iy + i * 13;
        int selected = (row == a->sel);
        if (selected) c_rect(c, cx + 2, ry, L.list_w, 13, hi);
        uint16_t fg = selected ? C_WHITE : C_BLACK;
        uint16_t dim = selected ? C_HILITE : C_SHADOW;
        char sz[24];
        int name_w = L.list_w - 18 - 46;
        if (a->has_parent && row == 0) {
            mini_icon(c, 0, cx + 3, ry);
            c_text(c, cx + 18, ry + 2, "..", fg, 1);
            snprintf(sz, sizeof sz, "<DIR>");
        } else {
            FsEntry *e = &a->entries[row - a->has_parent];
            if (e->is_dir) mini_icon(c, 0, cx + 3, ry);
            else mini_icon(c, 3, cx + 4, ry);
            c_text_clip(c, cx + 18, ry + 2, name_w, e->name, fg, 1);
            if (e->is_dir) snprintf(sz, sizeof sz, "<DIR>");
            else ui_size(sz, sizeof sz, e->size);
        }
        int tw = c_text_w(sz, 1);
        c_text(c, cx + 2 + L.list_w - 4 - tw, ry + 2, sz, dim, 1);
    }

    if (L.has_scroll) {
        sb_track(c, L.sb_x, L.track_y, L.track_h);
        sb_arrow(c, L.sb_x, L.sb_y, 0);
        sb_arrow(c, L.sb_x, L.sb_y + L.sb_h - 11, 1);
        sb_thumb(c, L.sb_x + 1, L.thumb_y, L.thumb_h - 0 < 14 ? 14 : L.thumb_h);
    }

    /* status bar */
    int sy = cy + ch - 14;
    c_rect(c, cx, sy, cw, 14, C_FACE);
    ui_bevel(c, cx, sy, cw, 14, 1);
    char right[48];
    unsigned long long tot = 0, fr = 0;
    if (ui_sd_stats(&tot, &fr)) {
        char fb[24];
        ui_size(fb, sizeof fb, fr);
        snprintf(right, sizeof right, "Free: %s", fb);
    } else {
        snprintf(right, sizeof right, "Read-only");
    }
    int rw = c_text_w(right, 1);
    c_text(c, cx + cw - 5 - rw, sy + 3, right, C_BLACK, 1);
    int divx = cx + cw - 9 - rw;
    c_rect(c, divx, sy + 2, 1, 10, C_SHADOW);
    c_rect(c, divx + 1, sy + 2, 1, 10, C_LIGHT);
    char left[160];
    if (a->msg[0] && (a->msg_until == 0 || d->now_ms < a->msg_until)) snprintf(left, sizeof left, "%s", a->msg);
    else if (a->truncated) snprintf(left, sizeof left, "First %d items shown", a->count);
    else snprintf(left, sizeof left, "%d item%s", rows, rows == 1 ? "" : "s");
    c_text_clip(c, cx + 5, sy + 3, divx - cx - 9, left, C_BLACK, 1);
}

static void fm_pointer_down(Window *w, Desktop *d, int x, int y, int cx, int cy, int cw, int ch) {
    FileApp *a = (FileApp *)w->state;
    FmLayout L;
    fm_layout(a, cx, cy, cw, ch, &L);
    int rows = a->count + a->has_parent;

    if (L.has_scroll && x >= L.sb_x && x < L.sb_x + 11) {
        if (y >= L.sb_y && y < L.sb_y + 11) { fm_scroll_to(d, a, a->top - 1, L.visible); return; }
        if (y >= L.sb_y + L.sb_h - 11 && y < L.sb_y + L.sb_h) { fm_scroll_to(d, a, a->top + 1, L.visible); return; }
        if (y >= L.track_y && y < L.track_y + L.track_h) {
            if (y >= L.thumb_y && y < L.thumb_y + L.thumb_h) {
                a->drag_mode = 1;
                a->drag_y0 = y;
                a->drag_top0 = a->top;
                w->drag = DRAG_APP;
            } else {
                int page = L.visible > 1 ? L.visible - 1 : 1;
                fm_scroll_to(d, a, y < L.thumb_y ? a->top - page : a->top + page, L.visible);
            }
        }
        return;
    }

    if (x >= cx + 2 && x < cx + 2 + L.list_w && y >= L.iy && y < L.iy + L.visible * 13) {
        int row = a->top + (y - L.iy) / 13;
        if (row < 0 || row >= rows) return;
        int prev = a->sel;
        a->sel = row;
        if (a->has_parent && row == 0) { fm_go_up(d, w, a); return; }
        FsEntry *e = &a->entries[row - a->has_parent];
        if (e->is_dir) { fm_enter(d, w, a, e->name); return; }
        if (!is_text_name(e->name)) {
            fm_msg(d, a, "Only text files open in Notepad.");
            return;
        }
        if (prev == row) {
            a->msg[0] = 0;
            a->msg_until = 0;
            desktop_open_app(d, APP_NOTEPAD, e->path, 0);
        } else {
            a->msg_until = d->now_ms + 4000;
            snprintf(a->msg, sizeof a->msg, "Tap again to open in Notepad");
        }
        d->dirty = 1;
    }
}

static void fm_pointer_move(Window *w, Desktop *d, int x, int y, int cx, int cy, int cw, int ch) {
    FileApp *a = (FileApp *)w->state;
    (void)x;
    if (a->drag_mode != 1) return;
    FmLayout L;
    fm_layout(a, cx, cy, cw, ch, &L);
    int rows = a->count + a->has_parent;
    int span = L.track_h - L.thumb_h;
    int denom = rows - L.visible;
    if (span > 0 && denom > 0) {
        int nt = a->drag_top0 + (y - a->drag_y0) * denom / span;
        fm_scroll_to(d, a, nt, L.visible);
    }
}

static void fm_pointer_up(Window *w, Desktop *d, int x, int y, int cx, int cy, int cw, int ch) {
    FileApp *a = (FileApp *)w->state;
    (void)d; (void)x; (void)y; (void)cx; (void)cy; (void)cw; (void)ch;
    a->drag_mode = 0;
}

/* ----------------------------------------------------------------- notepad */

static void note_open(Window *w, const char *path) {
    NoteApp *n = (NoteApp *)w->state;
    snprintf(w->title, TITLE_MAX, "Notepad - %.50s", base_name(path));
    n->buf = NULL;
    n->lines = NULL;
    n->nlines = 0;
    n->len = 0;
    n->scroll = 0;
    n->drag_mode = 0;
    if (!path || !path[0]) { snprintf(n->err, sizeof n->err, "No file to open."); return; }
    FILE *f = fopen(path, "rb");
    if (!f) { snprintf(n->err, sizeof n->err, "Cannot open this file."); return; }
    n->buf = (char *)malloc(NOTEPAD_MAX_BYTES + 1);
    if (!n->buf) { fclose(f); snprintf(n->err, sizeof n->err, "Not enough memory."); return; }
    size_t got = fread(n->buf, 1, NOTEPAD_MAX_BYTES, f);
    fclose(f);
    int wlen = 0;
    for (size_t i = 0; i < got; i++) {
        char ch = n->buf[i];
        if (ch == '\r') continue;
        if (ch == '\t') ch = ' ';
        n->buf[wlen++] = ch;
    }
    n->buf[wlen] = 0;
    n->len = wlen;
    int nl = 1;
    for (int i = 0; i < wlen; i++) if (n->buf[i] == '\n') nl++;
    n->lines = (int *)malloc((size_t)nl * sizeof(int));
    if (!n->lines) {
        free(n->buf);
        n->buf = NULL;
        snprintf(n->err, sizeof n->err, "Not enough memory.");
        return;
    }
    n->nlines = nl;
    n->lines[0] = 0;
    int li = 1;
    for (int i = 0; i < wlen; i++) {
        if (n->buf[i] == '\n') { n->buf[i] = 0; n->lines[li++] = i + 1; }
    }
}

typedef struct {
    int vis;
    int sb_x, sb_y, sb_h;
    int track_y, track_h, thumb_y, thumb_h;
    int has_scroll;
} NoteLayout;

static void note_layout(const NoteApp *n, int cx, int cy, int cw, int ch, NoteLayout *L) {
    L->vis = ch / 10;
    if (L->vis < 1) L->vis = 1;
    L->sb_x = cx + cw - 13;
    L->sb_y = cy + 2;
    L->sb_h = ch - 4;
    L->track_y = L->sb_y + 11;
    L->track_h = L->sb_h - 22;
    if (L->track_h < 1) L->track_h = 1;
    L->has_scroll = n->nlines > L->vis;
    L->thumb_h = 14;
    L->thumb_y = L->track_y;
    if (L->has_scroll) {
        int th = L->track_h * L->vis / n->nlines;
        if (th < 14) th = 14;
        if (th > L->track_h) th = L->track_h;
        int denom = n->nlines - L->vis;
        int pos = denom > 0 ? n->scroll * (L->track_h - th) / denom : 0;
        L->thumb_h = th;
        L->thumb_y = L->track_y + pos;
    }
}

static void note_scroll_to(Desktop *d, NoteApp *n, int top, int vis) {
    int max_top = n->nlines - vis;
    if (max_top < 0) max_top = 0;
    if (top < 0) top = 0;
    if (top > max_top) top = max_top;
    if (top != n->scroll) { n->scroll = top; d->dirty = 1; }
}

static void note_draw(Window *w, Desktop *d, Canvas *c, int cx, int cy, int cw, int ch) {
    NoteApp *n = (NoteApp *)w->state;
    (void)d;
    c_rect(c, cx, cy, cw, ch, C_WHITE);
    NoteLayout L;
    note_layout(n, cx, cy, cw, ch, &L);
    if (n->err[0]) {
        c_text_center(c, cx + cw / 2, cy + ch / 2 - 4, n->err, rgb565(160, 30, 30), 1);
        return;
    }
    if (n->len == 0) {
        c_text_center(c, cx + cw / 2, cy + ch / 2 - 4, "(empty file)", C_SHADOW, 1);
    }
    int text_w = L.has_scroll ? (L.sb_x - cx - 8) : (cw - 8);
    for (int i = 0; i < L.vis; i++) {
        int line = n->scroll + i;
        if (line >= n->nlines) break;
        c_text_clip(c, cx + 4, cy + 3 + i * 10, text_w, n->buf + n->lines[line], C_BLACK, 1);
    }
    if (L.has_scroll) {
        sb_track(c, L.sb_x, L.track_y, L.track_h);
        sb_arrow(c, L.sb_x, L.sb_y, 0);
        sb_arrow(c, L.sb_x, L.sb_y + L.sb_h - 11, 1);
        sb_thumb(c, L.sb_x + 1, L.thumb_y, L.thumb_h);
    }
}

static void note_pointer_down(Window *w, Desktop *d, int x, int y, int cx, int cy, int cw, int ch) {
    NoteApp *n = (NoteApp *)w->state;
    NoteLayout L;
    note_layout(n, cx, cy, cw, ch, &L);
    if (!L.has_scroll || x < L.sb_x || x >= L.sb_x + 11) return;
    if (y >= L.sb_y && y < L.sb_y + 11) { note_scroll_to(d, n, n->scroll - 1, L.vis); return; }
    if (y >= L.sb_y + L.sb_h - 11 && y < L.sb_y + L.sb_h) { note_scroll_to(d, n, n->scroll + 1, L.vis); return; }
    if (y >= L.track_y && y < L.track_y + L.track_h) {
        if (y >= L.thumb_y && y < L.thumb_y + L.thumb_h) {
            n->drag_mode = 1;
            n->drag_y0 = y;
            n->drag_top0 = n->scroll;
            w->drag = DRAG_APP;
        } else {
            int page = L.vis > 1 ? L.vis - 1 : 1;
            note_scroll_to(d, n, y < L.thumb_y ? n->scroll - page : n->scroll + page, L.vis);
        }
    }
}

static void note_pointer_move(Window *w, Desktop *d, int x, int y, int cx, int cy, int cw, int ch) {
    NoteApp *n = (NoteApp *)w->state;
    (void)x;
    if (n->drag_mode != 1) return;
    NoteLayout L;
    note_layout(n, cx, cy, cw, ch, &L);
    int span = L.track_h - L.thumb_h;
    int denom = n->nlines - L.vis;
    if (span > 0 && denom > 0) {
        int nt = n->drag_top0 + (y - n->drag_y0) * denom / span;
        note_scroll_to(d, n, nt, L.vis);
    }
}

static void note_pointer_up(Window *w, Desktop *d, int x, int y, int cx, int cy, int cw, int ch) {
    NoteApp *n = (NoteApp *)w->state;
    (void)d; (void)x; (void)y; (void)cx; (void)cy; (void)cw; (void)ch;
    n->drag_mode = 0;
}

/* ---------------------------------------------------------------- settings */

static const char *wall_names[WALL_COUNT] = { "Teal Classic", "Bliss", "Sunset", "Midnight" };
static const char *theme_names[THEME_COUNT] = { "Classic Navy", "Slate Blue", "Plum" };
static const char *set_tab_names[4] = { "Desktop", "Look", "Storage", "About" };
static const int set_tab_w[4] = { 58, 42, 60, 44 };
static const char *set_icon_names[ICON_COUNT] = { "My 3DS", "Settings", "SD Card Info", "Read Me" };

static void draw_arrow_btn(Canvas *c, int x, int y, int dir) {
    /* dir: -1 left, +1 right */
    ui_button(c, x, y, 16, 16, 0);
    for (int i = 0; i < 5; i++) {
        int half = i < 3 ? i : 4 - i;           /* 0 1 2 1 0 */
        int xx = dir < 0 ? (x + 4 + i) : (x + 11 - i);
        c_rect(c, xx, y + 4 + 2 - half, 1, half * 2 + 1, C_BLACK);
    }
}

static void draw_tabs(Canvas *c, int page, int cx, int cy, int cw, int ch) {
    int py = cy + 15;
    c_rect(c, cx, py, cw, ch - 15, C_FACE);
    ui_bevel(c, cx, py, cw, ch - 15, 0);
    for (int pass = 0; pass < 2; pass++) {
        int tx = cx + 2;
        for (int i = 0; i < 4; i++) {
            int active = (i == page);
            int tw = set_tab_w[i];
            if ((pass == 1) == active) {
                ui_button(c, tx, cy + 1, tw, active ? 16 : 15, 0);
                int lw = c_text_w(set_tab_names[i], 1);
                int lx = tx + (tw - lw) / 2;
                if (active) ui_text_bold(c, lx, cy + 5, set_tab_names[i], C_BLACK);
                else c_text(c, lx, cy + 5, set_tab_names[i], C_BLACK, 1);
            }
            tx += tw + 2;
        }
    }
}

static void settings_draw(Window *w, Desktop *d, Canvas *c, int cx, int cy, int cw, int ch) {
    SettingsApp *s = (SettingsApp *)w->state;
    c_rect(c, cx, cy, cw, ch, C_FACE);
    draw_tabs(c, s->page, cx, cy, cw, ch);
    int ox = cx + 12, oy = cy + 26;
    if (s->page == PAGE_DESKTOP) {
        ui_text_bold(c, ox, oy, "Desktop icons", C_BLACK);
        c_text(c, ox, oy + 12, "Show these icons on the desktop:", C_DARK, 1);
        for (int i = 0; i < ICON_COUNT; i++) {
            int ry = oy + 26 + i * 17;
            draw_check(c, ox, ry, d->cfg.icon_visible[i]);
            c_text(c, ox + 18, ry + 2, set_icon_names[i], C_BLACK, 1);
        }
        c_text_wrap(c, ox, oy + 26 + ICON_COUNT * 17 + 4, cw - 24, 2,
                    "Hidden icons stay installed. Nothing is deleted.", C_DARK, 1);
    } else if (s->page == PAGE_LOOK) {
        int avail = cw - 24;
        int arrow2 = ox + avail - 16;
        int arrow1 = arrow2 - 18;
        int vx = ox + 80;
        int vw = arrow1 - 2 - vx;
        if (vw > 150) vw = 150;
        for (int row = 0; row < 2; row++) {
            int ry = oy + row * 22;
            const char *label = row == 0 ? "Wallpaper" : "Theme";
            const char *val = row == 0 ? wall_names[d->cfg.wallpaper] : theme_names[d->cfg.theme];
            c_text(c, ox, ry + 4, label, C_BLACK, 1);
            c_rect(c, vx, ry, vw, 16, C_WHITE);
            ui_bevel(c, vx, ry, vw, 16, 1);
            c_text(c, vx + (vw - c_text_w(val, 1)) / 2, ry + 4, val, C_BLACK, 1);
            draw_arrow_btn(c, arrow1, ry, -1);
            draw_arrow_btn(c, arrow2, ry, +1);
        }
        int ry3 = oy + 46;
        draw_check(c, ox, ry3, d->cfg.clock24);
        c_text(c, ox + 18, ry3 + 2, "Use 24-hour clock", C_BLACK, 1);
        c_text_wrap(c, ox, ry3 + 20, cw - 24, 2, "Changes apply at once and are saved on the SD card.", C_DARK, 1);
    } else if (s->page == PAGE_STORAGE) {
        ui_text_bold(c, ox, oy, "SD card storage", C_BLACK);
        unsigned long long tot = 0, fr = 0;
        if (ui_sd_stats(&tot, &fr)) {
            unsigned long long used = tot - fr;
            char a[24], b[24], line[64];
            int bw = cw - 24;
            if (bw > 220) bw = 220;
            ui_size(a, sizeof a, tot);
            snprintf(line, sizeof line, "Total: %s", a);
            c_text(c, ox, oy + 14, line, C_BLACK, 1);
            ui_size(b, sizeof b, used);
            snprintf(line, sizeof line, "Used:  %s", b);
            c_text(c, ox, oy + 25, line, C_BLACK, 1);
            ui_size(a, sizeof a, fr);
            snprintf(line, sizeof line, "Free:  %s", a);
            c_text(c, ox, oy + 36, line, C_BLACK, 1);
            c_rect(c, ox, oy + 50, bw, 10, C_WHITE);
            ui_bevel(c, ox, oy + 50, bw, 10, 1);
            int fill = tot ? (int)((double)used * 100.0 / (double)tot) : 0;
            int fw = (bw - 4) * fill / 100;
            if (fw < 2) fw = 2;
            if (fw > bw - 4) fw = bw - 4;
            uint16_t t, b2, hi;
            theme_colors(d, &t, &b2, &hi);
            (void)t; (void)b2;
            c_rect(c, ox + 2, oy + 52, fw, 6, hi);
            c_text_wrap(c, ox, oy + 63, cw - 24, 4,
                        "WinDS only reads the SD card. To free space, move old files to your PC backup, and hide icons you do not use.",
                        C_DARK, 1);
        } else {
            c_text(c, ox, oy + 16, "Could not read the SD card size.", C_DARK, 1);
            c_text_wrap(c, ox, oy + 32, cw - 24, 3,
                        "WinDS only reads the SD card. It never deletes your files.", C_DARK, 1);
        }
    } else {
        ui_text_bold(c, ox, oy, "WinDS 95  v" WINDS_VERSION, C_BLACK);
        c_text_wrap(c, ox, oy + 16, cw - 24, 8,
                    "A retro Windows-style desktop for the Nintendo 3DS.\n"
                    "Only reads the SD card. Saves settings in /3ds/WinDS/settings.cfg.\n"
                    "Made by wsgmilo-bit. Not affiliated with Microsoft or Nintendo.",
                    C_TEXT, 1);
    }
}

void apps_settings_goto(Window *w, int page) {
    if (!w || w->type != APP_SETTINGS || !w->state) return;
    if (page < 0 || page > PAGE_ABOUT) return;
    SettingsApp *s = (SettingsApp *)w->state;
    s->page = page;
}

static void settings_pointer_down(Window *w, Desktop *d, int x, int y, int cx, int cy, int cw, int ch) {
    SettingsApp *s = (SettingsApp *)w->state;
    (void)ch;
    if (y >= cy + 1 && y < cy + 17) {
        int tx = cx + 2;
        for (int i = 0; i < 4; i++) {
            if (x >= tx && x < tx + set_tab_w[i]) { s->page = i; d->dirty = 1; return; }
            tx += set_tab_w[i] + 2;
        }
    }
    int ox = cx + 12, oy = cy + 26;
    if (s->page == PAGE_DESKTOP) {
        for (int i = 0; i < ICON_COUNT; i++) {
            int ry = oy + 26 + i * 17;
            if (y >= ry - 2 && y < ry + 13 && x >= ox - 2 && x < ox + 18 + c_text_w(set_icon_names[i], 1)) {
                d->cfg.icon_visible[i] = !d->cfg.icon_visible[i];
                settings_save(d);
                d->dirty = 1;
                return;
            }
        }
    } else if (s->page == PAGE_LOOK) {
        int avail = cw - 24;
        int arrow2 = ox + avail - 16;
        int arrow1 = arrow2 - 18;
        int ry1 = oy, ry2 = oy + 22, ry3 = oy + 46;
        if (y >= ry1 && y < ry1 + 16) {
            if (x >= arrow1 && x < arrow1 + 16) {
                d->cfg.wallpaper = (d->cfg.wallpaper + WALL_COUNT - 1) % WALL_COUNT;
                settings_apply(d);
                settings_save(d);
                return;
            }
            if (x >= arrow2 && x < arrow2 + 16) {
                d->cfg.wallpaper = (d->cfg.wallpaper + 1) % WALL_COUNT;
                settings_apply(d);
                settings_save(d);
                return;
            }
        }
        if (y >= ry2 && y < ry2 + 16) {
            if (x >= arrow1 && x < arrow1 + 16) {
                d->cfg.theme = (d->cfg.theme + THEME_COUNT - 1) % THEME_COUNT;
                settings_apply(d);
                settings_save(d);
                return;
            }
            if (x >= arrow2 && x < arrow2 + 16) {
                d->cfg.theme = (d->cfg.theme + 1) % THEME_COUNT;
                settings_apply(d);
                settings_save(d);
                return;
            }
        }
        if (y >= ry3 - 2 && y < ry3 + 13 && x >= ox - 2 && x < ox + 18 + c_text_w("Use 24-hour clock", 1)) {
            d->cfg.clock24 = !d->cfg.clock24;
            settings_save(d);
            d->dirty = 1;
            return;
        }
    }
}

/* -------------------------------------------------------- read me / about */

static void about_draw(Window *w, Desktop *d, Canvas *c, int cx, int cy, int cw, int ch) {
    (void)w; (void)d; (void)ch;
    c_rect(c, cx, cy, cw, ch, C_FACE);
    int x = cx + 10, y = cy + 8;
    draw_flag(c, x, y + 3);
    c_text(c, x + 15, y + 1, "WinDS 95", C_BLACK, 2);
    c_text(c, x + 16, y + 20, "Version " WINDS_VERSION, C_DARK, 1);
    c_text_wrap(c, x, y + 38, cw - 20, 14,
                "A retro Windows-style desktop for the Nintendo 3DS.\n"
                "Touch or stick: mouse. A: click. B: close window. X: Start menu.\n"
                "Y and L/R: switch window. SELECT: desktop. START: shut down.\n"
                "The file manager is read-only and never deletes files.\n"
                "Settings live in /3ds/WinDS/settings.cfg.\n"
                "Not affiliated with Microsoft or Nintendo.",
                C_TEXT, 1);
}

/* ------------------------------------------------------------- shut down */

static void shutdown_btn_rect(int cx, int cy, int cw, int ch, int *x1, int *x2, int *by, int *bw, int *bh) {
    *bw = 78;
    *bh = 20;
    *by = cy + ch - 26;
    *x1 = cx + cw / 2 - *bw - 5;
    *x2 = cx + cw / 2 + 5;
}

static void shutdown_draw(Window *w, Desktop *d, Canvas *c, int cx, int cy, int cw, int ch) {
    (void)w; (void)d;
    c_rect(c, cx, cy, cw, ch, C_FACE);
    mini_icon(c, 4, cx + 12, cy + 8);
    ui_text_bold(c, cx + 30, cy + 10, "Shut down WinDS?", C_BLACK);
    c_text_wrap(c, cx + 12, cy + 27, cw - 24, 3, "Close WinDS and return to your 3DS menu. Your settings are saved.", C_TEXT, 1);
    int x1, x2, by, bw, bh;
    shutdown_btn_rect(cx, cy, cw, ch, &x1, &x2, &by, &bw, &bh);
    ui_button(c, x1, by, bw, bh, 0);
    c_text_center(c, x1 + bw / 2, by + 6, "Shut Down", C_BLACK, 1);
    ui_button(c, x2, by, bw, bh, 0);
    c_text_center(c, x2 + bw / 2, by + 6, "Cancel", C_BLACK, 1);
}

static void shutdown_pointer_down(Window *w, Desktop *d, int x, int y, int cx, int cy, int cw, int ch) {
    int x1, x2, by, bw, bh;
    shutdown_btn_rect(cx, cy, cw, ch, &x1, &x2, &by, &bw, &bh);
    if (y >= by && y < by + bh) {
        if (x >= x1 && x < x1 + bw) { d->quit = 1; return; }
        if (x >= x2 && x < x2 + bw) { desktop_close_self(d, w); return; }
    }
}

/* --------------------------------------------------------------- lifecycle */

void apps_init_window(Desktop *d, Window *w) {
    switch (w->type) {
    case APP_FILES: {
        FileApp *a = (FileApp *)w->state;
        const char *root = d->pending_arg ? d->pending_arg : WINDS_ROOT;
        snprintf(a->cwd, sizeof a->cwd, "%s", root);
        size_t n = strlen(a->cwd);
        if (n == 0 || a->cwd[n - 1] != '/') {
            if (n + 1 < sizeof a->cwd) { a->cwd[n] = '/'; a->cwd[n + 1] = 0; }
        }
        a->sel = -1;
        fm_reload(d, w, a);
        break;
    }
    case APP_SETTINGS: {
        SettingsApp *s = (SettingsApp *)w->state;
        snprintf(w->title, TITLE_MAX, "Settings");
        s->page = d->pending_page >= 0 && d->pending_page <= PAGE_ABOUT ? d->pending_page : PAGE_DESKTOP;
        break;
    }
    case APP_ABOUT:
        snprintf(w->title, TITLE_MAX, "Read Me - WinDS 95");
        break;
    case APP_NOTEPAD:
        note_open(w, d->pending_arg ? d->pending_arg : "");
        break;
    case APP_SHUTDOWN:
        snprintf(w->title, TITLE_MAX, "Shut Down WinDS");
        break;
    default:
        break;
    }
}

void apps_close_window(Window *w) {
    if (w->type == APP_NOTEPAD && w->state) {
        NoteApp *n = (NoteApp *)w->state;
        free(n->buf);
        free(n->lines);
        n->buf = NULL;
        n->lines = NULL;
    }
    free(w->state);
    w->state = NULL;
}

void apps_expire_messages(Desktop *d) {
    for (int i = 0; i < MAX_WINDOWS; i++) {
        Window *w = d->wins[i];
        if (!w || w->type != APP_FILES || !w->state) continue;
        FileApp *a = (FileApp *)w->state;
        if (a->msg_until != 0 && d->now_ms >= a->msg_until) {
            a->msg_until = 0;
            a->msg[0] = 0;
            d->dirty = 1;
        }
    }
}

void apps_draw(Window *w, Desktop *d, Canvas *c, int cx, int cy, int cw, int ch) {
    switch (w->type) {
    case APP_FILES: fm_draw(w, d, c, cx, cy, cw, ch); break;
    case APP_SETTINGS: settings_draw(w, d, c, cx, cy, cw, ch); break;
    case APP_ABOUT: about_draw(w, d, c, cx, cy, cw, ch); break;
    case APP_NOTEPAD: note_draw(w, d, c, cx, cy, cw, ch); break;
    case APP_SHUTDOWN: shutdown_draw(w, d, c, cx, cy, cw, ch); break;
    default: break;
    }
}

void apps_pointer_down(Window *w, Desktop *d, int x, int y, int cx, int cy, int cw, int ch) {
    switch (w->type) {
    case APP_FILES: fm_pointer_down(w, d, x, y, cx, cy, cw, ch); break;
    case APP_SETTINGS: settings_pointer_down(w, d, x, y, cx, cy, cw, ch); break;
    case APP_NOTEPAD: note_pointer_down(w, d, x, y, cx, cy, cw, ch); break;
    case APP_SHUTDOWN: shutdown_pointer_down(w, d, x, y, cx, cy, cw, ch); break;
    default: break;
    }
}

void apps_pointer_move(Window *w, Desktop *d, int x, int y, int cx, int cy, int cw, int ch) {
    switch (w->type) {
    case APP_FILES: fm_pointer_move(w, d, x, y, cx, cy, cw, ch); break;
    case APP_NOTEPAD: note_pointer_move(w, d, x, y, cx, cy, cw, ch); break;
    default: break;
    }
}

void apps_pointer_up(Window *w, Desktop *d, int x, int y, int cx, int cy, int cw, int ch) {
    switch (w->type) {
    case APP_FILES: fm_pointer_up(w, d, x, y, cx, cy, cw, ch); break;
    case APP_NOTEPAD: note_pointer_up(w, d, x, y, cx, cy, cw, ch); break;
    default: break;
    }
}
