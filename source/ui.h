// WinDS 95 - shared types for the desktop, window manager and apps.
// No 3DS headers here, so the same code runs on a PC in the preview harness.
#pragma once
#include <stdint.h>
#include <stddef.h>
#include "draw.h"

#define WINDS_VERSION "1.0.0"

#define SCR_W 400
#define SCR_H 240
#define DESK_H (SCR_H - 22)     /* desktop area above the taskbar */
#define BOT_W 320
#define BOT_H 240
#define TOUCH_H 192             /* 0.8x mirror of the 400x240 desktop */

#define MAX_WINDOWS 5
#define FM_MAX_ENTRIES 160
#define NOTEPAD_MAX_BYTES 65536
#define NAME_LEN 256
#define PATH_LEN 640
#define TITLE_MAX 72

/* The SD card. The PC preview compiles the same code with another root. */
#ifndef WINDS_ROOT
#define WINDS_ROOT "sdmc:/"
#endif
#ifndef WINDS_CONFIG_DIR
#define WINDS_CONFIG_DIR "sdmc:/3ds/WinDS"
#endif

enum { APP_NONE = 0, APP_FILES, APP_SETTINGS, APP_ABOUT, APP_NOTEPAD, APP_SHUTDOWN };
enum { WALL_TEAL = 0, WALL_BLISS, WALL_SUNSET, WALL_MIDNIGHT, WALL_COUNT };
enum { THEME_CLASSIC = 0, THEME_SLATE, THEME_PLUM, THEME_COUNT };
enum { ICON_MY3DS = 0, ICON_SETTINGS, ICON_STORAGE, ICON_README, ICON_COUNT };
enum { KEY_BACK = 1, KEY_STARTMENU, KEY_NEXT, KEY_PREV, KEY_SHOWDESKTOP, KEY_SHUTDOWN };
enum { DRAG_NONE = 0, DRAG_WINDOW, DRAG_APP };
enum { PAGE_DESKTOP = 0, PAGE_LOOK, PAGE_STORAGE, PAGE_ABOUT };

/* Classic Windows-style palette */
#define C_BLACK    rgb565(0, 0, 0)
#define C_WHITE    rgb565(255, 255, 255)
#define C_FACE     rgb565(192, 192, 192)
#define C_LIGHT    rgb565(255, 255, 255)
#define C_HILITE   rgb565(223, 223, 223)
#define C_SHADOW   rgb565(128, 128, 128)
#define C_DARK     rgb565(64, 64, 64)
#define C_NAVY     rgb565(0, 0, 128)
#define C_TEAL     rgb565(0, 128, 128)
#define C_INACT_T  rgb565(128, 128, 128)
#define C_INACT_B  rgb565(176, 176, 176)
#define C_INACT_TX rgb565(223, 223, 223)
#define C_YELLOW   rgb565(255, 204, 64)
#define C_RED      rgb565(196, 40, 40)
#define C_GREEN    rgb565(40, 140, 60)
#define C_TEXT     rgb565(16, 16, 16)

typedef struct {
    int wallpaper, theme, clock24;
    int icon_visible[ICON_COUNT];
} Settings;

typedef struct Window Window;

struct Window {
    int type;                    /* APP_* */
    char title[TITLE_MAX];
    int x, y, w, h;              /* current rectangle */
    int rx, ry, rw, rh;          /* restored rectangle (maximize) */
    int minimized, maximized;
    int z;                       /* higher = in front */
    int drag;                    /* DRAG_NONE / DRAG_WINDOW / DRAG_APP */
    int drag_off_x, drag_off_y;
    void *state;                 /* app-private data, owned by apps.c */
};

typedef struct Desktop {
    Settings cfg;
    Window *wins[MAX_WINDOWS];
    int nwins;
    int active;                  /* slot index, or -1 */
    int z_counter;
    int start_open;
    int icon_sel;                /* desktop icon id, or -1 */
    int cursor_x, cursor_y;
    int mouse_down;
    float move_acc_x, move_acc_y;
    int quit;
    int dirty;
    int wall_dirty;
    long now_ms;
    int last_clock_key;
    const char *pending_arg;     /* used by desktop_open_app while a window is made */
    int pending_page;
} Desktop;

typedef struct {
    char name[NAME_LEN];
    char path[PATH_LEN];
    int is_dir;
    unsigned long long size;
} FsEntry;

/* ui.c */
void desktop_init(Desktop *d);
void desktop_shutdown(Desktop *d);
void desktop_update(Desktop *d, float dt, float ax, float ay, long now_ms);
void desktop_pointer_down(Desktop *d, int x, int y);
void desktop_pointer_move(Desktop *d, int x, int y);
void desktop_pointer_up(Desktop *d, int x, int y);
void desktop_click(Desktop *d);
void desktop_key(Desktop *d, int key);
void desktop_strip(Desktop *d, int button);
void desktop_draw_top(Desktop *d, Canvas *c);
void desktop_draw_bottom(const Canvas *frame, Canvas *bot);
int desktop_open_app(Desktop *d, int type, const char *arg, int page);
void desktop_close_window(Desktop *d, int slot);
void desktop_close_self(Desktop *d, Window *w);
void desktop_focus_window(Desktop *d, int slot);
void desktop_mark_dirty(Desktop *d);
void settings_save(Desktop *d);
void settings_apply(Desktop *d);
void theme_colors(const Desktop *d, uint16_t *top, uint16_t *bot, uint16_t *hi);
void settings_load(Settings *s);
int icon_at(Desktop *d, int x, int y);
int start_item_at(Desktop *d, int x, int y);
void start_activate(Desktop *d, int idx);
void draw_icons(Desktop *d, Canvas *c, uint16_t hi);
void draw_start_menu(Desktop *d, Canvas *c, uint16_t top, uint16_t bot, uint16_t hi);
void ui_wallpaper_render(Desktop *d, Canvas *c);

/* Shared retro widgets (ui.c) */
void ui_bevel(Canvas *c, int x, int y, int w, int h, int sunken);
void ui_button(Canvas *c, int x, int y, int w, int h, int pressed);
void ui_text_bold(Canvas *c, int x, int y, const char *s, uint16_t color);
void ui_size(char *buf, size_t cap, unsigned long long n);
int ui_sd_stats(unsigned long long *total, unsigned long long *freeb);
void draw_flag(Canvas *c, int x, int y);
void mini_icon(Canvas *c, int kind, int x, int y);

/* apps.c: window payloads owned by the app layer */
size_t apps_state_size(int type);
void apps_init_window(Desktop *d, Window *w);
void apps_close_window(Window *w);
void apps_draw(Window *w, Desktop *d, Canvas *c, int cx, int cy, int cw, int ch);
void apps_pointer_down(Window *w, Desktop *d, int x, int y, int cx, int cy, int cw, int ch);
void apps_pointer_move(Window *w, Desktop *d, int x, int y, int cx, int cy, int cw, int ch);
void apps_pointer_up(Window *w, Desktop *d, int x, int y, int cx, int cy, int cw, int ch);
void apps_settings_goto(Window *w, int page);
void apps_expire_messages(Desktop *d);
