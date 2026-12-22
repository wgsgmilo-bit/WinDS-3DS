// WinDS 95 - settings, wallpapers, desktop icons, Start menu and shared widgets.
// Taskbar, window manager, input routing and rendering live in desktop.c.
#include "ui.h"
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <time.h>

/* ------------------------------------------------------------------ basics */

static int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

void theme_colors(const Desktop *d, uint16_t *top, uint16_t *bot, uint16_t *hi) {
    switch (d->cfg.theme) {
    case THEME_SLATE:
        *top = rgb565(22, 48, 92); *bot = rgb565(58, 110, 165); *hi = rgb565(30, 84, 150);
        break;
    case THEME_PLUM:
        *top = rgb565(92, 8, 64); *bot = rgb565(196, 64, 128); *hi = rgb565(128, 0, 96);
        break;
    case THEME_CLASSIC:
    default:
        *top = rgb565(0, 0, 128); *bot = rgb565(16, 132, 208); *hi = rgb565(0, 0, 128);
        break;
    }
}

void desktop_mark_dirty(Desktop *d) { d->dirty = 1; }

void ui_bevel(Canvas *c, int x, int y, int w, int h, int sunken) {
    uint16_t otl = sunken ? C_DARK : C_LIGHT;
    uint16_t obr = sunken ? C_LIGHT : C_DARK;
    uint16_t itl = sunken ? C_SHADOW : C_FACE;
    uint16_t ibr = sunken ? C_FACE : C_SHADOW;
    c_rect(c, x, y, w, 1, otl);
    c_rect(c, x, y, 1, h, otl);
    c_rect(c, x, y + h - 1, w, 1, obr);
    c_rect(c, x + w - 1, y, 1, h, obr);
    if (w > 2 && h > 2) {
        c_rect(c, x + 1, y + 1, w - 2, 1, itl);
        c_rect(c, x + 1, y + 1, 1, h - 2, itl);
        c_rect(c, x + 1, y + h - 2, w - 2, 1, ibr);
        c_rect(c, x + w - 2, y + 1, 1, h - 2, ibr);
    }
}

void ui_button(Canvas *c, int x, int y, int w, int h, int pressed) {
    c_rect(c, x, y, w, h, C_FACE);
    ui_bevel(c, x, y, w, h, pressed);
}

void ui_text_bold(Canvas *c, int x, int y, const char *s, uint16_t color) {
    c_text(c, x, y, s, color, 1);
    c_text(c, x + 1, y, s, color, 1);
}

void ui_size(char *buf, size_t cap, unsigned long long n) {
    if (n >= 1024ULL * 1024ULL * 1024ULL) snprintf(buf, cap, "%.1f GB", (double)n / 1073741824.0);
    else if (n >= 1024ULL * 1024ULL) snprintf(buf, cap, "%.1f MB", (double)n / 1048576.0);
    else if (n >= 1024ULL) snprintf(buf, cap, "%.1f KB", (double)n / 1024.0);
    else snprintf(buf, cap, "%llu B", n);
}

int ui_sd_stats(unsigned long long *total, unsigned long long *freeb) {
    struct statvfs st;
    if (statvfs(WINDS_ROOT, &st) != 0) return 0;
    unsigned long long unit = st.f_frsize ? (unsigned long long)st.f_frsize : (unsigned long long)st.f_bsize;
    unsigned long long t = (unsigned long long)st.f_blocks * unit;
    unsigned long long f = (unsigned long long)st.f_bavail * unit;
    if (t == 0) return 0;
    if (f > t) f = t;
    *total = t;
    *freeb = f;
    return 1;
}

/* ---------------------------------------------------------------- settings */

static const char *cfg_path(void) { return WINDS_CONFIG_DIR "/settings.cfg"; }

static void settings_defaults(Settings *s) {
    s->wallpaper = WALL_TEAL;
    s->theme = THEME_CLASSIC;
    s->clock24 = 1;
    for (int i = 0; i < ICON_COUNT; i++) s->icon_visible[i] = 1;
}

void settings_load(Settings *s) {
    settings_defaults(s);
    FILE *f = fopen(cfg_path(), "r");
    if (!f) return;
    char line[128];
    while (fgets(line, sizeof line, f)) {
        char key[32];
        int val;
        if (sscanf(line, " %31[^= \t\r\n] = %d", key, &val) != 2) continue;
        if (strcmp(key, "wallpaper") == 0) s->wallpaper = clampi(val, 0, WALL_COUNT - 1);
        else if (strcmp(key, "theme") == 0) s->theme = clampi(val, 0, THEME_COUNT - 1);
        else if (strcmp(key, "clock24") == 0) s->clock24 = val ? 1 : 0;
        else if (strcmp(key, "icon_my3ds") == 0) s->icon_visible[ICON_MY3DS] = val ? 1 : 0;
        else if (strcmp(key, "icon_settings") == 0) s->icon_visible[ICON_SETTINGS] = val ? 1 : 0;
        else if (strcmp(key, "icon_storage") == 0) s->icon_visible[ICON_STORAGE] = val ? 1 : 0;
        else if (strcmp(key, "icon_readme") == 0) s->icon_visible[ICON_README] = val ? 1 : 0;
    }
    fclose(f);
}

void settings_save(Desktop *d) {
    mkdir(WINDS_CONFIG_DIR, 0777);
    FILE *f = fopen(cfg_path(), "w");
    if (!f) return;
    fprintf(f, "wallpaper=%d\n", d->cfg.wallpaper);
    fprintf(f, "theme=%d\n", d->cfg.theme);
    fprintf(f, "clock24=%d\n", d->cfg.clock24);
    fprintf(f, "icon_my3ds=%d\n", d->cfg.icon_visible[ICON_MY3DS]);
    fprintf(f, "icon_settings=%d\n", d->cfg.icon_visible[ICON_SETTINGS]);
    fprintf(f, "icon_storage=%d\n", d->cfg.icon_visible[ICON_STORAGE]);
    fprintf(f, "icon_readme=%d\n", d->cfg.icon_visible[ICON_README]);
    fclose(f);
}

void settings_apply(Desktop *d) {
    d->wall_dirty = 1;
    d->dirty = 1;
}

/* --------------------------------------------------------------- wallpapers */

static uint16_t wall_px[SCR_W * SCR_H];

static void wall_teal(Canvas *c) {
    for (int y = 0; y < SCR_H; y++) {
        uint16_t base = c_lerp565(rgb565(0, 138, 138), rgb565(0, 104, 112), y * 255 / (SCR_H - 1));
        for (int x = 0; x < SCR_W; x++) {
            uint16_t col = base;
            if (((x + y) & 7) == 0) col = c_lerp565(base, rgb565(0, 74, 84), 46);
            c->px[y * SCR_W + x] = col;
        }
    }
}

static void wall_bliss(Canvas *c) {
    static int h1[SCR_W], h2[SCR_W];
    for (int x = 0; x < SCR_W; x++) {
        float u = (float)x / (float)(SCR_W - 1);
        h1[x] = 150 + (int)(17.0f * sinf(u * 6.0f + 0.5f) + 9.0f * sinf(u * 2.3f + 1.0f) + 4.0f * sinf(u * 13.0f));
        h2[x] = 188 + (int)(11.0f * sinf(u * 5.2f + 1.8f) + 5.0f * sinf(u * 11.0f + 0.3f));
    }
    static const int clouds[][3] = {
        {62, 46, 22}, {88, 55, 16}, {40, 56, 15}, {110, 60, 12},
        {252, 76, 20}, {276, 66, 16}, {228, 82, 14}, {300, 82, 12},
        {340, 122, 18}, {362, 128, 12}, {320, 132, 11},
        {150, 28, 14}, {168, 34, 11}, {136, 36, 9},
    };
    int nc = (int)(sizeof(clouds) / sizeof(clouds[0]));
    for (int y = 0; y < SCR_H; y++) {
        for (int x = 0; x < SCR_W; x++) {
            uint16_t col;
            if (y >= h2[x]) {
                int t = (y - h2[x]) * 255 / 48; if (t > 255) t = 255;
                col = c_lerp565(rgb565(88, 166, 58), rgb565(28, 100, 42), t);
            } else if (y >= h1[x]) {
                int t = (y - h1[x]) * 255 / 42; if (t > 255) t = 255;
                col = c_lerp565(rgb565(130, 196, 68), rgb565(58, 140, 46), t);
            } else {
                int t = y * 255 / 150; if (t > 255) t = 255;
                col = c_lerp565(rgb565(28, 100, 204), rgb565(184, 222, 248), t);
                for (int k = 0; k < nc; k++) {
                    int dx = x - clouds[k][0], dy = y - clouds[k][1], r = clouds[k][2];
                    if (dx * dx + dy * dy <= r * r) {
                        uint16_t white = dy > r / 3 ? rgb565(214, 226, 246) : rgb565(248, 251, 255);
                        col = c_lerp565(col, white, 235);
                    }
                }
            }
            c->px[y * SCR_W + x] = col;
        }
    }
}

static void wall_sunset(Canvas *c) {
    for (int y = 0; y < SCR_H; y++) {
        for (int x = 0; x < SCR_W; x++) {
            uint16_t col;
            if (y < 122) col = c_lerp565(rgb565(36, 22, 88), rgb565(196, 70, 104), y * 255 / 122);
            else {
                int t = (y - 122) * 255 / 60; if (t > 255) t = 255;
                col = c_lerp565(rgb565(196, 70, 104), rgb565(250, 180, 96), t);
            }
            int dx = x - 262, dy = y - 126;
            int d2 = dx * dx + dy * dy;
            if (d2 <= 23 * 23) col = rgb565(255, 238, 170);
            else if (d2 <= 30 * 30) col = c_lerp565(col, rgb565(255, 214, 130), 120);
            float u = (float)x / (float)(SCR_W - 1);
            int m1 = 154 + (int)(17.0f * sinf(u * 7.0f + 0.4f) + 8.0f * sinf(u * 17.0f));
            int m2 = 186 + (int)(10.0f * sinf(u * 5.0f + 2.1f) + 5.0f * sinf(u * 14.0f + 1.0f));
            if (y >= m1) {
                int t = (y - m1) * 255 / 40; if (t > 255) t = 255;
                col = c_lerp565(rgb565(78, 46, 96), rgb565(40, 24, 62), t);
            }
            if (y >= m2) {
                int t = (y - m2) * 255 / 40; if (t > 255) t = 255;
                col = c_lerp565(rgb565(38, 24, 58), rgb565(18, 12, 34), t);
            }
            if (y >= 208) {
                int wy = y - 208;
                col = c_lerp565(rgb565(42, 28, 68), rgb565(20, 14, 40), wy * 255 / 32);
                int half = 26 - wy * 20 / 32;
                if (half > 0 && (x - 262) > -half && (x - 262) < half && ((wy & 3) == 0 || (wy & 3) == 1))
                    col = c_lerp565(col, rgb565(255, 200, 110), 150);
            }
            c->px[y * SCR_W + x] = col;
        }
    }
}

static void wall_midnight(Canvas *c) {
    c_grad_v(c, 0, 0, SCR_W, SCR_H, rgb565(5, 9, 34), rgb565(32, 52, 110));
    unsigned int s = 0x1234567u;
    for (int i = 0; i < 140; i++) {
        s = s * 1103515245u + 12345u;
        int x = (int)((s >> 8) % SCR_W);
        s = s * 1103515245u + 12345u;
        int y = (int)((s >> 8) % 170);
        s = s * 1103515245u + 12345u;
        int b = (int)((s >> 8) % 3);
        uint16_t col = b == 0 ? C_WHITE : (b == 1 ? rgb565(190, 205, 255) : rgb565(120, 140, 200));
        c_rect(c, x, y, 1, 1, col);
    }
    int mx = 306, my = 54;
    for (int y = my - 23; y <= my + 23; y++) {
        for (int x = mx - 23; x <= mx + 23; x++) {
            if (x < 0 || x >= SCR_W || y < 0 || y >= SCR_H) continue;
            int d1 = (x - mx) * (x - mx) + (y - my) * (y - my);
            int dx2 = x - (mx + 10), dy2 = y - (my - 4);
            int d2 = dx2 * dx2 + dy2 * dy2;
            if (d1 <= 23 * 23 && d2 > 20 * 20) c->px[y * SCR_W + x] = rgb565(238, 232, 196);
        }
    }
    int x = 0;
    s = 0x9E3779B9u;
    while (x < SCR_W) {
        s = s * 1103515245u + 12345u;
        int bw = 18 + (int)((s >> 12) % 22);
        s = s * 1103515245u + 12345u;
        int bh = 20 + (int)((s >> 12) % 34);
        int top = SCR_H - bh;
        c_rect(c, x, top, bw, bh, rgb565(9, 13, 32));
        c_rect(c, x, top, bw, 1, rgb565(44, 58, 104));
        for (int wy = top + 5; wy < SCR_H - 4; wy += 7) {
            for (int wx = x + 4; wx < x + bw - 3; wx += 6) {
                s = s * 1103515245u + 12345u;
                if ((s >> 16) & 1) c_rect(c, wx, wy, 2, 3, ((s >> 20) & 3) ? rgb565(250, 214, 110) : rgb565(140, 200, 240));
            }
        }
        x += bw + 2;
    }
}

static void build_wallpaper(Desktop *d) {
    Canvas wc;
    c_init(&wc, wall_px, SCR_W, SCR_H);
    switch (d->cfg.wallpaper) {
    case WALL_BLISS: wall_bliss(&wc); break;
    case WALL_SUNSET: wall_sunset(&wc); break;
    case WALL_MIDNIGHT: wall_midnight(&wc); break;
    case WALL_TEAL:
    default: wall_teal(&wc); break;
    }
    d->wall_dirty = 0;
}

void ui_wallpaper_render(Desktop *d, Canvas *c) {
    if (d->wall_dirty) build_wallpaper(d);
    memcpy(c->px, wall_px, (size_t)SCR_W * SCR_H * sizeof(uint16_t));
}

/* -------------------------------------------------------------- little art */

void draw_flag(Canvas *c, int x, int y) {
    c_rect(c, x, y + 1, 4, 4, rgb565(220, 50, 50));
    c_rect(c, x + 5, y, 4, 4, rgb565(60, 170, 60));
    c_rect(c, x, y + 6, 4, 4, rgb565(50, 110, 220));
    c_rect(c, x + 5, y + 5, 4, 4, rgb565(250, 200, 50));
}

void mini_icon(Canvas *c, int kind, int x, int y) {
    /* 12x12 icons for menus and task buttons. kind: 0 folder 1 gear 2 card 3 page 4 power 5 notepad */
    switch (kind) {
    case 0:
        c_rect(c, x + 1, y + 1, 4, 2, rgb565(150, 110, 20));
        c_rect(c, x, y + 2, 12, 9, rgb565(150, 110, 20));
        c_rect(c, x + 1, y + 3, 10, 7, rgb565(246, 202, 84));
        c_rect(c, x + 1, y + 3, 10, 1, rgb565(255, 232, 150));
        break;
    case 1:
        c_rect(c, x + 4, y, 4, 12, rgb565(80, 84, 96));
        c_rect(c, x, y + 4, 12, 4, rgb565(80, 84, 96));
        c_disc(c, x + 5, y + 5, 4, rgb565(80, 84, 96));
        c_disc(c, x + 5, y + 5, 3, rgb565(190, 194, 204));
        c_rect(c, x + 5, y + 5, 2, 2, rgb565(50, 54, 66));
        break;
    case 2:
        c_rect(c, x + 1, y + 1, 9, 10, C_BLACK);
        c_rect(c, x + 2, y + 2, 7, 8, rgb565(48, 110, 200));
        c_rect(c, x + 3, y + 5, 5, 4, C_WHITE);
        break;
    case 3:
        c_rect(c, x + 2, y, 8, 12, C_BLACK);
        c_rect(c, x + 3, y + 1, 6, 10, C_WHITE);
        c_rect(c, x + 3, y + 1, 2, 10, rgb565(70, 125, 205));
        c_rect(c, x + 6, y + 3, 3, 1, rgb565(90, 90, 100));
        c_rect(c, x + 6, y + 5, 3, 1, rgb565(90, 90, 100));
        c_rect(c, x + 6, y + 7, 2, 1, rgb565(90, 90, 100));
        break;
    case 4:
        c_disc(c, x + 5, y + 5, 5, rgb565(170, 34, 34));
        c_disc(c, x + 5, y + 5, 4, rgb565(232, 72, 64));
        c_rect(c, x + 4, y + 3, 2, 5, C_WHITE);
        break;
    case 5:
    default:
        c_rect(c, x + 1, y, 10, 12, rgb565(40, 70, 140));
        c_rect(c, x + 2, y + 1, 8, 10, C_WHITE);
        c_rect(c, x + 2, y + 1, 2, 10, rgb565(70, 125, 205));
        c_rect(c, x + 5, y + 3, 4, 1, rgb565(80, 80, 90));
        c_rect(c, x + 5, y + 5, 4, 1, rgb565(80, 80, 90));
        c_rect(c, x + 5, y + 7, 3, 1, rgb565(80, 80, 90));
        break;
    }
}

static void icon_my3ds(Canvas *c, int x, int y) {
    c_rect(c, x + 4, y + 1, 24, 15, C_BLACK);
    c_rect(c, x + 5, y + 2, 22, 13, rgb565(74, 80, 108));
    c_rect(c, x + 8, y + 4, 16, 9, rgb565(16, 28, 58));
    c_rect(c, x + 9, y + 5, 14, 7, rgb565(64, 150, 230));
    c_rect(c, x + 10, y + 6, 12, 2, rgb565(150, 210, 250));
    c_rect(c, x + 8, y + 15, 16, 2, rgb565(36, 38, 50));
    c_rect(c, x + 2, y + 17, 28, 13, C_BLACK);
    c_rect(c, x + 3, y + 18, 26, 11, rgb565(74, 80, 108));
    c_rect(c, x + 8, y + 20, 16, 7, rgb565(16, 28, 58));
    c_rect(c, x + 9, y + 21, 14, 5, rgb565(64, 150, 230));
    c_rect(c, x + 5, y + 22, 2, 2, rgb565(204, 208, 218));
    c_rect(c, x + 25, y + 20, 2, 2, rgb565(232, 86, 86));
}

static void icon_gear(Canvas *c, int x, int y) {
    uint16_t metal = rgb565(198, 202, 212), dark = rgb565(56, 60, 74), mid = rgb565(120, 126, 142), hole = rgb565(24, 28, 42);
    int cx = x + 16, cy = y + 16;
    c_rect(c, cx - 4, y + 1, 8, 30, dark);
    c_rect(c, x + 1, cy - 4, 30, 8, dark);
    c_rect(c, x + 5, y + 5, 7, 7, dark);
    c_rect(c, x + 20, y + 5, 7, 7, dark);
    c_rect(c, x + 5, y + 20, 7, 7, dark);
    c_rect(c, x + 20, y + 20, 7, 7, dark);
    c_rect(c, cx - 3, y + 2, 6, 28, mid);
    c_rect(c, x + 2, cy - 3, 28, 6, mid);
    c_rect(c, x + 6, y + 6, 5, 5, mid);
    c_rect(c, x + 21, y + 6, 5, 5, mid);
    c_rect(c, x + 6, y + 21, 5, 5, mid);
    c_rect(c, x + 21, y + 21, 5, 5, mid);
    c_disc(c, cx, cy, 11, dark);
    c_disc(c, cx, cy, 9, metal);
    c_disc(c, cx, cy, 4, hole);
    c_rect(c, x + 9, y + 8, 4, 2, C_WHITE);
}

static void icon_sdcard(Canvas *c, int x, int y) {
    uint16_t blue = rgb565(48, 110, 200), gold = rgb565(238, 206, 90);
    for (int r = 0; r < 4; r++) c_rect(c, x + 9, y + 3 + r, 11 + r, 1, C_BLACK);
    c_rect(c, x + 9, y + 7, 16, 23, C_BLACK);
    for (int r = 0; r < 3; r++) c_rect(c, x + 10, y + 4 + r, 10 + r, 1, blue);
    c_rect(c, x + 10, y + 7, 14, 22, blue);
    c_rect(c, x + 10, y + 7, 14, 1, rgb565(120, 180, 240));
    c_rect(c, x + 11, y + 4, 2, 3, gold);
    c_rect(c, x + 14, y + 4, 2, 3, gold);
    c_rect(c, x + 17, y + 4, 2, 3, gold);
    c_round_rect(c, x + 12, y + 12, 10, 12, 2, C_WHITE);
    c_rect(c, x + 14, y + 15, 6, 1, rgb565(120, 130, 150));
    c_rect(c, x + 14, y + 18, 6, 1, rgb565(120, 130, 150));
    c_rect(c, x + 14, y + 21, 4, 1, rgb565(120, 130, 150));
    c_rect(c, x + 21, y + 8, 1, 3, rgb565(150, 200, 250));
}

static void icon_readme(Canvas *c, int x, int y) {
    c_rect(c, x + 7, y + 2, 18, 28, C_BLACK);
    c_rect(c, x + 8, y + 3, 16, 26, C_WHITE);
    c_rect(c, x + 8, y + 3, 3, 26, rgb565(70, 125, 205));
    for (int i = 0; i < 6; i++) c_rect(c, x + 9, y + 6 + i * 4, 1, 1, C_WHITE);
    c_rect(c, x + 20, y + 3, 4, 4, rgb565(170, 170, 178));
    c_rect(c, x + 21, y + 4, 3, 3, rgb565(226, 226, 232));
    for (int i = 0; i < 5; i++) c_rect(c, x + 14, y + 8 + i * 4, i == 4 ? 6 : 9, 1, rgb565(76, 76, 88));
}

static const char *icon_labels[ICON_COUNT] = { "My 3DS", "Settings", "SD Card Info", "Read Me" };

#define ICON_CELL_X 4
#define ICON_CELL_W 100
#define ICON_CELL_H 52
#define ICON_Y0 6

int icon_at(Desktop *d, int x, int y) {
    int slot = 0;
    for (int i = 0; i < ICON_COUNT; i++) {
        if (!d->cfg.icon_visible[i]) continue;
        int cy = ICON_Y0 + slot * ICON_CELL_H;
        if (x >= ICON_CELL_X && x < ICON_CELL_X + ICON_CELL_W && y >= cy && y < cy + ICON_CELL_H - 1) return i;
        slot++;
    }
    return -1;
}

void draw_icons(Desktop *d, Canvas *c, uint16_t hi) {
    int slot = 0;
    for (int i = 0; i < ICON_COUNT; i++) {
        if (!d->cfg.icon_visible[i]) continue;
        int cy = ICON_Y0 + slot * ICON_CELL_H;
        int cx = ICON_CELL_X + ICON_CELL_W / 2;
        int ix = cx - 16, iy = cy + 1;
        switch (i) {
        case ICON_MY3DS: icon_my3ds(c, ix, iy); break;
        case ICON_SETTINGS: icon_gear(c, ix, iy); break;
        case ICON_STORAGE: icon_sdcard(c, ix, iy); break;
        case ICON_README: icon_readme(c, ix, iy); break;
        default: break;
        }
        const char *lab = icon_labels[i];
        int tw = c_text_w(lab, 1);
        int tx = cx - tw / 2;
        int ty = cy + 35;
        if (d->icon_sel == i) {
            c_rect(c, tx - 3, ty - 1, tw + 6, 11, hi);
            c_text(c, tx, ty, lab, C_WHITE, 1);
        } else {
            c_text(c, tx + 1, ty + 1, lab, C_BLACK, 1);
            c_text(c, tx, ty, lab, C_WHITE, 1);
        }
        slot++;
    }
}

/* -------------------------------------------------------------- Start menu */

typedef struct { int kind; const char *label; int action; } StartItem;

static const StartItem start_items[] = {
    { 0, "File Manager", APP_FILES },
    { 1, "Settings", APP_SETTINGS },
    { 2, "SD Card Info", 100 + PAGE_STORAGE },
    { 3, "Read Me", APP_ABOUT },
    { -1, NULL, 0 },
    { 4, "Shut Down...", APP_SHUTDOWN },
};
#define START_N ((int)(sizeof(start_items) / sizeof(start_items[0])))
#define START_X 2
#define START_W 172
#define START_ITEM_H 18
#define START_SEP_H 7
#define START_PAD 5

static int start_menu_h(void) {
    int h = START_PAD * 2;
    for (int i = 0; i < START_N; i++) h += start_items[i].kind < 0 ? START_SEP_H : START_ITEM_H;
    return h;
}

static int start_menu_y(void) { return DESK_H - start_menu_h(); }

int start_item_at(Desktop *d, int x, int y) {
    int iy = start_menu_y() + START_PAD;
    for (int i = 0; i < START_N; i++) {
        int h = start_items[i].kind < 0 ? START_SEP_H : START_ITEM_H;
        if (start_items[i].kind >= 0 && x >= START_X + 24 && x < START_X + START_W - 4 &&
            y >= iy && y < iy + h) return i;
        iy += h;
    }
    (void)d;
    return -1;
}

void draw_start_menu(Desktop *d, Canvas *c, uint16_t top, uint16_t bot, uint16_t hi) {
    int mx = START_X, my = start_menu_y(), mw = START_W, mh = start_menu_h();
    c_rect(c, mx, my, mw, mh, C_FACE);
    ui_bevel(c, mx, my, mw, mh, 0);
    c_grad_v(c, mx + 3, my + 3, 20, mh - 6, top, bot);
    static const char *brand = "WinDS";
    for (int i = 0; i < 5; i++) {
        int by = my + mh - 14 - (4 - i) * 14;
        char ch[2] = { brand[i], 0 };
        c_text(c, mx + 10, by + 1, ch, top, 1);
        c_text(c, mx + 9, by, ch, C_WHITE, 1);
        c_text(c, mx + 10, by, ch, C_WHITE, 1);
    }
    int ix = mx + 27, iw = mw - 33;
    int iy = my + START_PAD;
    for (int i = 0; i < START_N; i++) {
        const StartItem *it = &start_items[i];
        if (it->kind < 0) {
            c_rect(c, ix, iy + 2, iw, 1, C_SHADOW);
            c_rect(c, ix, iy + 3, iw, 1, C_LIGHT);
            iy += START_SEP_H;
            continue;
        }
        int hover = (d->cursor_x >= mx + 24 && d->cursor_x < mx + mw - 4 &&
                     d->cursor_y >= iy && d->cursor_y < iy + START_ITEM_H);
        if (hover) c_rect(c, mx + 25, iy, mw - 30, START_ITEM_H, hi);
        mini_icon(c, it->kind, ix, iy + 3);
        uint16_t col = hover ? C_WHITE : C_BLACK;
        if (hover) {
            c_text(c, ix + 18, iy + 5, it->label, col, 1);
            c_text(c, ix + 19, iy + 5, it->label, col, 1);
        } else {
            c_text(c, ix + 18, iy + 5, it->label, col, 1);
        }
        iy += START_ITEM_H;
    }
}

void start_activate(Desktop *d, int idx) {
    int action = start_items[idx].action;
    d->start_open = 0;
    if (action >= 100) desktop_open_app(d, APP_SETTINGS, NULL, action - 100);
    else desktop_open_app(d, action, NULL, 0);
    d->dirty = 1;
}
