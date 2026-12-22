// WinDS 95 - taskbar, window manager, input routing, rendering and lifecycle.
#include "ui.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

static void text_bold_clip(Canvas *c, int x, int y, int maxw, const char *s, uint16_t color) {
    c_text_clip(c, x, y, maxw, s, color, 1);
    if (maxw > 8) c_text_clip(c, x + 1, y, maxw - 1, s, color, 1);
}

/* ---------------------------------------------------------------- taskbar */

#define START_BTN_X 2
#define START_BTN_W 62
#define TASKBAR_BTN_X 66

static void taskbar_layout(Desktop *d, int *tray_x, int *tray_w, int *btn_w) {
    *tray_w = d->cfg.clock24 ? 48 : 58;
    *tray_x = SCR_W - 2 - *tray_w;
    int n = d->nwins > 0 ? d->nwins : 1;
    int avail = *tray_x - 4 - TASKBAR_BTN_X;
    int bw = (avail - (n - 1) * 2) / n;
    if (bw > 84) bw = 84;
    if (bw < 20) bw = 20;
    *btn_w = bw;
}

static int taskbar_btn_slot_at(Desktop *d, int x, int y, int *out_x) {
    int tray_x, tray_w, bw;
    taskbar_layout(d, &tray_x, &tray_w, &bw);
    int k = 0;
    for (int i = 0; i < MAX_WINDOWS; i++) {
        if (!d->wins[i]) continue;
        int bx = TASKBAR_BTN_X + k * (bw + 2);
        if (x >= bx && x < bx + bw && y >= DESK_H + 2 && y < DESK_H + 20) {
            if (out_x) *out_x = bx;
            return i;
        }
        k++;
    }
    return -1;
}

static void clock_now(const Desktop *d, char *buf, size_t cap, int *key) {
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    if (!tm) {
        snprintf(buf, cap, "--:--");
        if (key) *key = -1;
        return;
    }
    if (d->cfg.clock24) {
        snprintf(buf, cap, "%02d:%02d", tm->tm_hour % 24, tm->tm_min % 60);
    } else {
        int h = tm->tm_hour % 12;
        if (h == 0) h = 12;
        snprintf(buf, cap, "%d:%02d%c", h, tm->tm_min % 60, tm->tm_hour < 12 ? 'A' : 'P');
    }
    if (key) *key = (tm->tm_hour % 24) * 60 + (tm->tm_min % 60);
}

static int app_mini_kind(int type) {
    switch (type) {
    case APP_FILES: return 0;
    case APP_SETTINGS: return 1;
    case APP_ABOUT: return 3;
    case APP_NOTEPAD: return 5;
    case APP_SHUTDOWN: return 4;
    default: return 3;
    }
}

static void draw_taskbar(Desktop *d, Canvas *c, uint16_t hi) {
    int by = DESK_H;
    c_rect(c, 0, by, SCR_W, SCR_H - by, C_FACE);
    c_rect(c, 0, by, SCR_W, 1, C_LIGHT);
    c_rect(c, 0, by + 1, SCR_W, 1, C_HILITE);

    ui_button(c, START_BTN_X, by + 2, START_BTN_W, 18, d->start_open);
    int off = d->start_open ? 1 : 0;
    draw_flag(c, START_BTN_X + 5 + off, by + 6 + off);
    ui_text_bold(c, START_BTN_X + 19 + off, by + 7 + off, "Start", C_BLACK);

    int tray_x, tray_w, bw;
    taskbar_layout(d, &tray_x, &tray_w, &bw);
    int k = 0;
    for (int i = 0; i < MAX_WINDOWS; i++) {
        Window *w = d->wins[i];
        if (!w) continue;
        int bx = TASKBAR_BTN_X + k * (bw + 2);
        int active = (d->active == i && !w->minimized);
        if (active) {
            c_rect(c, bx, by + 2, bw, 18, C_HILITE);
            ui_bevel(c, bx, by + 2, bw, 18, 1);
        } else {
            ui_button(c, bx, by + 2, bw, 18, 0);
        }
        mini_icon(c, app_mini_kind(w->type), bx + 4, by + 6);
        if (active) text_bold_clip(c, bx + 17, by + 7, bw - 20, w->title, C_BLACK);
        else c_text_clip(c, bx + 17, by + 7, bw - 20, w->title, C_BLACK, 1);
        k++;
    }

    c_rect(c, tray_x, by + 3, tray_w, 16, C_FACE);
    ui_bevel(c, tray_x, by + 3, tray_w, 16, 1);
    char clk[16];
    clock_now(d, clk, sizeof clk, NULL);
    int tw = c_text_w(clk, 1);
    c_text(c, tray_x + (tray_w - tw) / 2, by + 7, clk, C_BLACK, 1);
    (void)hi;
}

/* ---------------------------------------------------------------- windows */

static void win_content_rect(const Window *w, int *cx, int *cy, int *cw, int *ch) {
    *cx = w->x + 4;
    *cy = w->y + 19;
    *cw = w->w - 8;
    *ch = w->h - 23;
}

static void win_btn_rect(const Window *w, int which, int *bx, int *by, int *bw, int *bh) {
    /* which: 0 close, 1 maximize, 2 minimize */
    *bw = 13;
    *bh = 12;
    *bx = w->x + w->w - 17 - which * 14;
    *by = w->y + 4;
}

static void draw_title_button(Canvas *c, int bx, int by, int kind) {
    ui_button(c, bx, by, 13, 12, 0);
    if (kind == 0) {
        c_line(c, bx + 4, by + 3, bx + 8, by + 8, C_BLACK);
        c_line(c, bx + 8, by + 3, bx + 4, by + 8, C_BLACK);
        c_line(c, bx + 4, by + 4, bx + 8, by + 9, C_BLACK);
        c_line(c, bx + 8, by + 4, bx + 4, by + 9, C_BLACK);
    } else if (kind == 1) {
        c_rect(c, bx + 3, by + 2, 8, 8, C_BLACK);
        c_rect(c, bx + 4, by + 4, 6, 5, C_FACE);
    } else {
        c_rect(c, bx + 3, by + 8, 8, 2, C_BLACK);
    }
}

static void draw_window(Desktop *d, Canvas *c, Window *w) {
    int active = (d->active >= 0 && d->active < MAX_WINDOWS && d->wins[d->active] == w);
    uint16_t ttop, tbot, hi;
    theme_colors(d, &ttop, &tbot, &hi);
    (void)hi;

    c_rect(c, w->x, w->y, w->w, w->h, C_FACE);
    ui_bevel(c, w->x, w->y, w->w, w->h, 0);

    int tx = w->x + 3, ty = w->y + 3, tw = w->w - 6, th = 14;
    if (active) c_grad_h(c, tx, ty, tw, th, ttop, tbot);
    else c_grad_h(c, tx, ty, tw, th, C_INACT_T, C_INACT_B);
    int ttx = tx + 4, tmax = tw - 48;
    if (active) text_bold_clip(c, ttx, ty + 3, tmax, w->title, C_WHITE);
    else c_text_clip(c, ttx, ty + 3, tmax, w->title, C_INACT_TX, 1);
    for (int k = 0; k < 3; k++) {
        int bx, by, bw, bh;
        win_btn_rect(w, k, &bx, &by, &bw, &bh);
        draw_title_button(c, bx, by, k);
    }

    int cx, cy, cw, ch;
    win_content_rect(w, &cx, &cy, &cw, &ch);
    if (cw > 0 && ch > 0) {
        c_set_clip(c, cx, cy, cw, ch);
        apps_draw(w, d, c, cx, cy, cw, ch);
        c_reset_clip(c);
    }
}

static const char *cursor_rows[16] = {
    "X..........",
    "XX.........",
    "XWX........",
    "XWWX.......",
    "XWWWX......",
    "XWWWWX.....",
    "XWWWWWX....",
    "XWWWWWWX...",
    "XWWWWWWWX..",
    "XWWWWWWWWX.",
    "XWWWWWXXXXX",
    "XWWXWWX....",
    "XWX.XWWX...",
    "XX..XWWX...",
    "X....XWWX..",
    ".....XWWX..",
};

static void draw_cursor(Canvas *c, int x, int y) {
    for (int ry = 0; ry < 16; ry++) {
        const char *row = cursor_rows[ry];
        for (int rx = 0; rx < 11 && row[rx]; rx++) {
            if (row[rx] == 'X') c_px(c, x + rx, y + ry, C_BLACK);
            else if (row[rx] == 'W') c_px(c, x + rx, y + ry, C_WHITE);
        }
    }
}

/* ------------------------------------------------------------ window mgmt */

static void focus_top(Desktop *d) {
    int best = -1, bestz = -1;
    for (int i = 0; i < MAX_WINDOWS; i++) {
        Window *w = d->wins[i];
        if (w && !w->minimized && w->z > bestz) { bestz = w->z; best = i; }
    }
    d->active = best;
}

void desktop_focus_window(Desktop *d, int slot) {
    if (slot < 0 || slot >= MAX_WINDOWS || !d->wins[slot]) return;
    d->wins[slot]->minimized = 0;
    d->active = slot;
    d->wins[slot]->z = ++d->z_counter;
    d->dirty = 1;
}

void desktop_close_window(Desktop *d, int slot) {
    if (slot < 0 || slot >= MAX_WINDOWS || !d->wins[slot]) return;
    Window *w = d->wins[slot];
    apps_close_window(w);
    free(w);
    d->wins[slot] = NULL;
    if (d->nwins > 0) d->nwins--;
    if (d->active == slot) focus_top(d);
    d->dirty = 1;
}

void desktop_close_self(Desktop *d, Window *w) {
    for (int i = 0; i < MAX_WINDOWS; i++)
        if (d->wins[i] == w) { desktop_close_window(d, i); return; }
}

static void default_window_rect(Desktop *d, int type, Window *w) {
    int off = (d->nwins % 3) * 6;
    switch (type) {
    case APP_FILES: w->x = 40; w->y = 18; w->w = 306; w->h = 176; break;
    case APP_SETTINGS: w->x = 50; w->y = 20; w->w = 300; w->h = 172; break;
    case APP_ABOUT: w->x = 50; w->y = 14; w->w = 300; w->h = 196; break;
    case APP_NOTEPAD: w->x = 34; w->y = 14; w->w = 322; w->h = 184; break;
    case APP_SHUTDOWN: w->x = 82; w->y = 58; w->w = 236; w->h = 106; break;
    default: w->x = 60; w->y = 30; w->w = 260; w->h = 150; break;
    }
    if (type != APP_SHUTDOWN) {
        w->x += off;
        w->y += off;
        if (w->x + w->w > SCR_W - 2) w->x = SCR_W - 2 - w->w;
        if (w->y + w->h > DESK_H - 2) w->y = DESK_H - 2 - w->h;
        if (w->x < 0) w->x = 0;
        if (w->y < 0) w->y = 0;
    }
}

int desktop_open_app(Desktop *d, int type, const char *arg, int page) {
    d->start_open = 0;
    for (int i = 0; i < MAX_WINDOWS; i++) {
        Window *w = d->wins[i];
        if (!w || w->type != type) continue;
        if (type == APP_SETTINGS) apps_settings_goto(w, page);
        desktop_focus_window(d, i);
        return i;
    }
    int slot = -1;
    for (int i = 0; i < MAX_WINDOWS; i++) if (!d->wins[i]) { slot = i; break; }
    if (slot < 0) return -1;
    Window *w = (Window *)calloc(1, sizeof(Window));
    if (!w) return -1;
    size_t sz = apps_state_size(type);
    w->state = sz ? calloc(1, sz) : NULL;
    if (sz && !w->state) { free(w); return -1; }
    w->type = type;
    default_window_rect(d, type, w);
    w->rx = w->x; w->ry = w->y; w->rw = w->w; w->rh = w->h;
    w->z = ++d->z_counter;
    w->minimized = 0;
    w->maximized = 0;
    w->drag = DRAG_NONE;
    d->wins[slot] = w;
    d->nwins++;
    d->pending_arg = arg;
    d->pending_page = page;
    apps_init_window(d, w);
    d->pending_arg = NULL;
    d->pending_page = 0;
    d->active = slot;
    d->dirty = 1;
    return slot;
}

static void icon_open(Desktop *d, int id) {
    switch (id) {
    case ICON_MY3DS: desktop_open_app(d, APP_FILES, NULL, 0); break;
    case ICON_SETTINGS: desktop_open_app(d, APP_SETTINGS, NULL, PAGE_DESKTOP); break;
    case ICON_STORAGE: desktop_open_app(d, APP_SETTINGS, NULL, PAGE_STORAGE); break;
    case ICON_README: desktop_open_app(d, APP_ABOUT, NULL, 0); break;
    default: break;
    }
}

static void cycle_window(Desktop *d, int dir) {
    int slots[MAX_WINDOWS], n = 0;
    for (int i = 0; i < MAX_WINDOWS; i++) if (d->wins[i]) slots[n++] = i;
    if (n == 0) return;
    for (int a = 1; a < n; a++) {
        int key = slots[a], b = a - 1;
        while (b >= 0 && d->wins[slots[b]]->z < d->wins[key]->z) { slots[b + 1] = slots[b]; b--; }
        slots[b + 1] = key;
    }
    int pos = -1;
    for (int i = 0; i < n; i++) if (slots[i] == d->active) pos = i;
    int next = pos < 0 ? 0 : (pos + dir + n) % n;
    d->start_open = 0;
    desktop_focus_window(d, slots[next]);
}

static void show_desktop(Desktop *d) {
    for (int i = 0; i < MAX_WINDOWS; i++) if (d->wins[i]) d->wins[i]->minimized = 1;
    d->active = -1;
    d->start_open = 0;
    d->dirty = 1;
}

static void taskbar_click(Desktop *d, int x, int y) {
    if (x >= START_BTN_X && x < START_BTN_X + START_BTN_W && y >= DESK_H + 2 && y < DESK_H + 20) {
        d->start_open = !d->start_open;
        d->dirty = 1;
        return;
    }
    int slot = taskbar_btn_slot_at(d, x, y, NULL);
    if (slot >= 0) {
        Window *w = d->wins[slot];
        if (d->active == slot && !w->minimized) {
            w->minimized = 1;
            focus_top(d);
        } else {
            desktop_focus_window(d, slot);
        }
        d->dirty = 1;
    }
}

static int top_window_at(Desktop *d, int x, int y) {
    int best = -1, bestz = -1;
    for (int i = 0; i < MAX_WINDOWS; i++) {
        Window *w = d->wins[i];
        if (!w || w->minimized) continue;
        if (x >= w->x && x < w->x + w->w && y >= w->y && y < w->y + w->h && w->z > bestz) {
            bestz = w->z;
            best = i;
        }
    }
    return best;
}

/* ------------------------------------------------------------------ input */

static void set_cursor(Desktop *d, int x, int y) {
    x = clampi(x, 0, SCR_W - 1);
    y = clampi(y, 0, SCR_H - 1);
    if (x != d->cursor_x || y != d->cursor_y) {
        d->cursor_x = x;
        d->cursor_y = y;
        d->dirty = 1;
    }
}

void desktop_pointer_down(Desktop *d, int x, int y) {
    set_cursor(d, x, y);
    d->mouse_down = 1;
    d->dirty = 1;

    if (d->start_open) {
        int idx = start_item_at(d, x, y);
        if (idx >= 0) start_activate(d, idx);
        else d->start_open = 0;
        return;
    }
    if (y >= DESK_H) { taskbar_click(d, x, y); return; }

    int slot = top_window_at(d, x, y);
    if (slot < 0) {
        /* No window here: the desktop and its icons get the click. */
        int icon = icon_at(d, x, y);
        if (icon >= 0) { d->icon_sel = icon; icon_open(d, icon); return; }
        d->icon_sel = -1;
        return;
    }
    Window *w = d->wins[slot];
    int was_active = (d->active == slot);
    if (!was_active) desktop_focus_window(d, slot);

    int cx, cy, cw, ch;
    win_content_rect(w, &cx, &cy, &cw, &ch);

    if (y >= w->y + 3 && y < w->y + 19) {
        for (int k = 0; k < 3; k++) {
            int bx, by, bw, bh;
            win_btn_rect(w, k, &bx, &by, &bw, &bh);
            if (x >= bx && x < bx + bw && y >= by && y < by + bh) {
                if (k == 0) desktop_close_window(d, slot);
                else if (k == 1) {
                    if (!w->maximized) {
                        w->rx = w->x; w->ry = w->y; w->rw = w->w; w->rh = w->h;
                        w->x = 0; w->y = 0; w->w = SCR_W; w->h = DESK_H;
                        w->maximized = 1;
                    } else {
                        w->x = w->rx; w->y = w->ry; w->w = w->rw; w->h = w->rh;
                        w->maximized = 0;
                    }
                    d->dirty = 1;
                } else {
                    w->minimized = 1;
                    focus_top(d);
                    d->dirty = 1;
                }
                return;
            }
        }
        if (y < w->y + 19 && !w->maximized) {
            w->drag = DRAG_WINDOW;
            w->drag_off_x = x - w->x;
            w->drag_off_y = y - w->y;
        }
        return;
    }
    if (x >= cx && x < cx + cw && y >= cy && y < cy + ch) {
        apps_pointer_down(w, d, x, y, cx, cy, cw, ch);
    }
}

void desktop_pointer_move(Desktop *d, int x, int y) {
    set_cursor(d, x, y);
    if (!d->mouse_down) return;
    for (int i = 0; i < MAX_WINDOWS; i++) {
        Window *w = d->wins[i];
        if (!w) continue;
        if (w->drag == DRAG_WINDOW) {
            int nx = x - w->drag_off_x, ny = y - w->drag_off_y;
            int minx = 68 - w->w, maxx = SCR_W - 68;
            int maxy = DESK_H - 20;
            if (nx < minx) nx = minx;
            if (nx > maxx) nx = maxx;
            if (ny < 0) ny = 0;
            if (ny > maxy) ny = maxy;
            if (nx != w->x || ny != w->y) { w->x = nx; w->y = ny; d->dirty = 1; }
            return;
        }
        if (w->drag == DRAG_APP) {
            int cx, cy, cw, ch;
            win_content_rect(w, &cx, &cy, &cw, &ch);
            apps_pointer_move(w, d, x, y, cx, cy, cw, ch);
            return;
        }
    }
}

void desktop_pointer_up(Desktop *d, int x, int y) {
    set_cursor(d, x, y);
    d->mouse_down = 0;
    for (int i = 0; i < MAX_WINDOWS; i++) {
        Window *w = d->wins[i];
        if (!w) continue;
        if (w->drag == DRAG_APP) {
            int cx, cy, cw, ch;
            win_content_rect(w, &cx, &cy, &cw, &ch);
            apps_pointer_up(w, d, x, y, cx, cy, cw, ch);
        }
        if (w->drag != DRAG_NONE) { w->drag = DRAG_NONE; d->dirty = 1; }
    }
}

void desktop_click(Desktop *d) {
    int x = d->cursor_x, y = d->cursor_y;
    desktop_pointer_down(d, x, y);
    desktop_pointer_up(d, x, y);
}

void desktop_strip(Desktop *d, int button) {
    switch (button) {
    case 0: d->start_open = !d->start_open; break;
    case 1: show_desktop(d); break;
    case 2:
        if (d->active >= 0) desktop_close_window(d, d->active);
        break;
    case 3: cycle_window(d, 1); break;
    default: break;
    }
    d->dirty = 1;
}

void desktop_key(Desktop *d, int key) {
    switch (key) {
    case KEY_BACK:
        if (d->start_open) d->start_open = 0;
        else if (d->active >= 0) desktop_close_window(d, d->active);
        break;
    case KEY_STARTMENU:
        d->start_open = !d->start_open;
        break;
    case KEY_NEXT:
        cycle_window(d, 1);
        break;
    case KEY_PREV:
        cycle_window(d, -1);
        break;
    case KEY_SHOWDESKTOP:
        show_desktop(d);
        break;
    case KEY_SHUTDOWN:
        desktop_open_app(d, APP_SHUTDOWN, NULL, 0);
        break;
    default:
        break;
    }
    d->dirty = 1;
}

void desktop_update(Desktop *d, float dt, float ax, float ay, long now_ms) {
    d->now_ms = now_ms;
    if (dt < 0.0f) dt = 0.0f;
    if (dt > 0.1f) dt = 0.1f;
    if (ax != 0.0f || ay != 0.0f) {
        d->move_acc_x += ax * 230.0f * dt;
        d->move_acc_y += ay * 230.0f * dt;
        int sx = (int)d->move_acc_x, sy = (int)d->move_acc_y;
        if (sx != 0 || sy != 0) {
            d->move_acc_x -= (float)sx;
            d->move_acc_y -= (float)sy;
            set_cursor(d, d->cursor_x + sx, d->cursor_y + sy);
        }
    }
    char clk[16];
    int key = -1;
    clock_now(d, clk, sizeof clk, &key);
    if (key != d->last_clock_key) {
        d->last_clock_key = key;
        d->dirty = 1;
    }
    apps_expire_messages(d);
}

/* ------------------------------------------------------------------ render */

void desktop_draw_top(Desktop *d, Canvas *c) {
    c_reset_clip(c);
    ui_wallpaper_render(d, c);

    uint16_t ttop, tbot, hi;
    theme_colors(d, &ttop, &tbot, &hi);

    draw_icons(d, c, hi);

    int order[MAX_WINDOWS], n = 0;
    for (int i = 0; i < MAX_WINDOWS; i++) if (d->wins[i] && !d->wins[i]->minimized) order[n++] = i;
    for (int a = 1; a < n; a++) {
        int key = order[a], b = a - 1;
        while (b >= 0 && d->wins[order[b]]->z > d->wins[key]->z) { order[b + 1] = order[b]; b--; }
        order[b + 1] = key;
    }
    for (int i = 0; i < n; i++) draw_window(d, c, d->wins[order[i]]);

    draw_taskbar(d, c, hi);
    if (d->start_open) draw_start_menu(d, c, ttop, tbot, hi);
    draw_cursor(c, d->cursor_x, d->cursor_y);
}

void desktop_draw_bottom(const Canvas *frame, Canvas *bot) {
    c_reset_clip(bot);
    for (int y = 0; y < TOUCH_H; y++) {
        const uint16_t *src = frame->px + (y * 240 / TOUCH_H) * SCR_W;
        uint16_t *dst = bot->px + y * BOT_W;
        for (int x = 0; x < BOT_W; x++) dst[x] = src[x * SCR_W / BOT_W];
    }
    c_rect(bot, 0, TOUCH_H, BOT_W, BOT_H - TOUCH_H, C_FACE);
    c_rect(bot, 0, TOUCH_H, BOT_W, 1, C_LIGHT);
    c_rect(bot, 0, TOUCH_H + 1, BOT_W, 1, C_HILITE);
    static const char *labels[4] = { "Start", "Desktop", "Close", "Next" };
    for (int i = 0; i < 4; i++) {
        int bx = 4 + i * 79, by = TOUCH_H + 8, bw = 75, bh = 34;
        ui_button(bot, bx, by, bw, bh, 0);
        c_text(bot, bx + (bw - c_text_w(labels[i], 1)) / 2, by + 13, labels[i], C_BLACK, 1);
    }
}

/* -------------------------------------------------------------- lifecycle */

void desktop_init(Desktop *d) {
    memset(d, 0, sizeof *d);
    settings_load(&d->cfg);
    d->active = -1;
    d->icon_sel = -1;
    d->start_open = 0;
    d->cursor_x = 200;
    d->cursor_y = 140;
    d->wall_dirty = 1;
    d->dirty = 1;
    d->last_clock_key = -2;
    d->now_ms = 0;
}

void desktop_shutdown(Desktop *d) {
    for (int i = 0; i < MAX_WINDOWS; i++)
        if (d->wins[i]) desktop_close_window(d, i);
}
