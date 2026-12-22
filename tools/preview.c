// PC preview and logic checks for WinDS 95.
// Build and run: make preview   (uses /tmp/winds_demo/ as a fake SD card)
// The same source/ui.c and source/apps.c run on the 3DS, so these checks
// exercise the real desktop code, not a copy.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "ui.h"

static uint16_t top_px[SCR_W * SCR_H];
static uint16_t bot_px[BOT_W * BOT_H];
static Canvas top, bot;
static Desktop d;
static const char *out_dir = "build/shots";
static int checks = 0, fails = 0;

#define CHECK(cond, what) do { \
    checks++; \
    if (cond) printf("ok: %s\n", what); \
    else { fails++; printf("FAIL: %s (line %d)\n", what, __LINE__); } \
} while (0)

static void wr(const char *rel, const char *text) {
    char p[PATH_LEN];
    snprintf(p, sizeof p, "%s%s", WINDS_ROOT, rel);
    FILE *f = fopen(p, "wb");
    if (!f) { fprintf(stderr, "cannot write %s\n", p); exit(2); }
    fputs(text, f);
    fclose(f);
}

static void md(const char *rel) {
    char p[PATH_LEN];
    snprintf(p, sizeof p, "%s%s", WINDS_ROOT, rel);
    if (mkdir(p, 0777) != 0 && rel[0] != 0) { /* already there is fine */ }
}

static void setup_demo(void) {
    int rc = system("rm -rf " WINDS_ROOT);
    (void)rc;
    md("");
    md("3ds"); md("3ds/WinDS");
    md("backups"); md("cias"); md("DCIM"); md("luma"); md("Nintendo 3DS");
    md("Nintendo 3DS/000400000f3d5700"); md("roms"); md("screenshots"); md("themes");
    wr("3ds/readme.txt",
       "WinDS 95 homebrew folder\n\n"
       "WinDS saves its settings in /3ds/WinDS/settings.cfg.\n"
       "It never changes or deletes other files on this SD card.\n");
    wr("3ds/homebrew_demo.txt", "Demo homebrew entry for the preview.\n");
    wr("Nintendo 3DS/000400000f3d5700/save.bin", "demo save data - not a real save\n");
    wr("cias/demo.cia", "demo placeholder file\n");
    wr("boot.3dsx", "demo placeholder file\n");
    wr("config.txt", "wifi=off\nbackup=first\n");
    wr("README.txt", "This is a demo SD card for the WinDS preview.\nNo real files are used.\n");
    wr("notes.txt",
       "WinDS 95 notes\n"
       "==============\n"
       "\n"
       "Line 01: This file is shown in the read-only Notepad.\n"
       "Line 02: Nothing in this window can change the file.\n"
       "Line 03: The scrollbar works with touch and with A.\n"
       "Line 04: Tap the arrows or drag the thumb.\n"
       "Line 05: Tap outside the thumb to move one page.\n"
       "Line 06: Close the window with B or the X button.\n"
       "Line 07: Make a backup of your SD card first.\n"
       "Line 08: Keep the backup away from the 3DS.\n"
       "Line 09: Check the backup before you change anything.\n"
       "Line 10: Hide icons you do not use.\n"
       "Line 11: Do not delete apps to save space.\n"
       "Line 12: Move old files to your PC backup instead.\n"
       "Line 13: The Status bar shows free space.\n"
       "Line 14: The address bar shows the current folder.\n"
       "Line 15: The '..' row goes up one folder.\n"
       "Line 16: Tap a folder to open it.\n"
       "Line 17: Tap a text file twice to open it.\n"
       "Line 18: Other file types stay closed.\n"
       "Line 19: This keeps the app safe and small.\n"
       "Line 20: End of the demo file.\n");
}

static void write_ppm(const char *path, const Canvas *c) {
    FILE *f = fopen(path, "wb");
    if (!f) { fprintf(stderr, "cannot write %s\n", path); exit(2); }
    fprintf(f, "P6\n%d %d\n255\n", c->w, c->h);
    for (int i = 0; i < c->w * c->h; i++) {
        uint16_t p = c->px[i];
        int r = (p >> 11) & 31, g = (p >> 5) & 63, b = p & 31;
        unsigned char rgb[3] = {
            (unsigned char)((r * 255 + 15) / 31),
            (unsigned char)((g * 255 + 31) / 63),
            (unsigned char)((b * 255 + 15) / 31),
        };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}

static void shot(const char *name) {
    desktop_draw_top(&d, &top);
    desktop_draw_bottom(&top, &bot);
    char p[512];
    snprintf(p, sizeof p, "%s/%s-top.ppm", out_dir, name);
    write_ppm(p, &top);
    snprintf(p, sizeof p, "%s/%s-bottom.ppm", out_dir, name);
    write_ppm(p, &bot);
    d.dirty = 0;
}

static void click(int x, int y) {
    desktop_pointer_down(&d, x, y);
    desktop_pointer_up(&d, x, y);
}

static void drag(int x0, int y0, int x1, int y1) {
    desktop_pointer_down(&d, x0, y0);
    desktop_pointer_move(&d, (x0 + x1) / 2, (y0 + y1) / 2);
    desktop_pointer_move(&d, x1, y1);
    desktop_pointer_up(&d, x1, y1);
}

static void tick(int ms) {
    for (int t = 0; t < ms; t += 16) desktop_update(&d, 1.0f / 60.0f, 0.0f, 0.0f, d.now_ms + 16);
}

static Window *find_win(int type) {
    for (int i = 0; i < MAX_WINDOWS; i++)
        if (d.wins[i] && d.wins[i]->type == type) return d.wins[i];
    return NULL;
}

static int cfg_has(const char *needle) {
    FILE *f = fopen(WINDS_CONFIG_DIR "/settings.cfg", "rb");
    if (!f) return 0;
    char buf[1024];
    size_t n = fread(buf, 1, sizeof buf - 1, f);
    fclose(f);
    buf[n] = 0;
    return strstr(buf, needle) != NULL;
}

int main(int argc, char **argv) {
    if (argc > 1) out_dir = argv[1];
    setup_demo();

    c_init(&top, top_px, SCR_W, SCR_H);
    c_init(&bot, bot_px, BOT_W, BOT_H);
    desktop_init(&d);
    tick(1000);
    shot("01-desktop-teal");
    CHECK(d.cfg.wallpaper == WALL_TEAL && d.cfg.theme == THEME_CLASSIC, "fresh start uses Teal Classic and Classic Navy");

    /* Start menu */
    click(28, DESK_H + 10);
    CHECK(d.start_open == 1, "Start button opens the Start menu");
    desktop_pointer_move(&d, 80, 125);
    shot("02-start-menu");

    /* File Manager from the Start menu */
    click(80, 125);
    CHECK(d.start_open == 0, "Start menu closes after a choice");
    Window *fm = find_win(APP_FILES);
    CHECK(fm != NULL, "File Manager opens");
    shot("03-file-manager");

    click(100, 60);                         /* row 0: folder "3ds" */
    CHECK(fm != NULL && strstr(fm->title, "3ds") != NULL, "File Manager enters a folder");
    shot("04-file-manager-3ds");

    click(100, 60);                         /* ".." back to the SD root */
    CHECK(fm != NULL && strcmp(fm->title, "File Manager - SD Card") == 0, "the '..' row goes up one folder");

    /* scroll down with the scrollbar arrow, then open notes.txt */
    click(334, 167);
    click(334, 167);
    click(334, 167);
    click(100, 165);                        /* first tap: select notes.txt */
    CHECK(find_win(APP_NOTEPAD) == NULL, "first tap on a text file only selects it");
    click(100, 165);                        /* second tap: open in Notepad */
    Window *np = find_win(APP_NOTEPAD);
    CHECK(np != NULL, "second tap opens the read-only Notepad");
    CHECK(np != NULL && strcmp(np->title, "Notepad - notes.txt") == 0, "Notepad title shows the file name");
    shot("05-notepad");

    /* Notepad scrollbar */
    click(350, 192);
    click(350, 192);
    shot("06-notepad-scrolled");

    /* Settings */
    desktop_key(&d, KEY_STARTMENU);
    click(80, 143);                         /* "Settings" */
    Window *sw = find_win(APP_SETTINGS);
    CHECK(sw != NULL, "Settings opens from the Start menu");
    shot("07-settings-desktop");
    int scx = sw->x + 4, scy = sw->y + 19, scw = sw->w - 8;

    click(scx + 2 + 58 + 2 + 20, scy + 8);  /* "Look" tab */
    int sox = scx + 12;
    int arrow2 = sox + (scw - 24) - 16 + 8;
    click(arrow2, scy + 26 + 8);            /* wallpaper -> Bliss */
    CHECK(d.cfg.wallpaper == WALL_BLISS, "wallpaper arrow selects Bliss");
    shot("08-settings-look-bliss");
    click(arrow2, scy + 26 + 22 + 8);       /* theme -> Slate */
    CHECK(d.cfg.theme == THEME_SLATE, "theme arrow selects Slate Blue");
    shot("09-settings-slate");

    click(scx + 2 + 58 + 2 + 42 + 2 + 30, scy + 8);  /* "Storage" tab */
    shot("10-settings-storage");
    click(scx + 2 + 58 + 2 + 42 + 2 + 60 + 2 + 22, scy + 8);  /* "About" tab */
    shot("11-settings-about");
    click(scx + 2 + 29, scy + 8);           /* "Desktop" tab */
    click(scx + 12 + 8, scy + 26 + 26 + 3 * 17 + 5);  /* hide "Read Me" icon */
    CHECK(d.cfg.icon_visible[ICON_README] == 0, "Desktop tab hides the Read Me icon");
    shot("12-settings-icon-hidden");
    CHECK(cfg_has("icon_readme=0") && cfg_has("wallpaper=1") && cfg_has("theme=1"), "settings.cfg is saved on disk");

    /* Read Me from the Start menu, with three windows open */
    desktop_key(&d, KEY_STARTMENU);
    click(90, 179);
    Window *aw = find_win(APP_ABOUT);
    CHECK(aw != NULL, "Read Me opens from the Start menu");
    shot("13-about-multi-window");
    int ax0 = aw->x, ay0 = aw->y;
    drag(ax0 + 120, ay0 + 10, ax0 + 144, ay0 + 20);
    CHECK(aw->x == ax0 + 24 && aw->y == ay0 + 10, "dragging the title bar moves the window");
    shot("14-about-dragged");
    click(aw->x + aw->w - 17 - 14 + 6, aw->y + 4 + 6);   /* maximize */
    CHECK(aw->maximized == 1 && aw->w == SCR_W && aw->h == DESK_H, "maximize button fills the desktop");
    shot("15-about-maximized");
    click(SCR_W - 17 - 14 + 6, 4 + 6);      /* restore */
    CHECK(aw->maximized == 0 && aw->w == 300, "maximize button restores the window");
    desktop_key(&d, KEY_BACK);
    CHECK(find_win(APP_ABOUT) == NULL, "B closes the active window");

    /* Shut Down dialog: cancel, then confirm */
    desktop_key(&d, KEY_STARTMENU);
    click(90, 204);
    CHECK(find_win(APP_SHUTDOWN) != NULL, "Shut Down... opens the dialog");
    shot("16-shutdown-dialog");
    click(244, 144);                        /* Cancel */
    CHECK(find_win(APP_SHUTDOWN) == NULL && d.quit == 0, "Cancel closes the dialog and keeps WinDS open");
    desktop_key(&d, KEY_SHUTDOWN);
    click(156, 144);                        /* Shut Down */
    CHECK(d.quit == 1, "Shut Down asks the app to exit");
    d.quit = 0;
    desktop_key(&d, KEY_BACK);              /* close the dialog for the next checks */
    CHECK(find_win(APP_SHUTDOWN) == NULL, "dialog closes after Shut Down");

    /* Show desktop + remaining wallpapers */
    desktop_key(&d, KEY_SHOWDESKTOP);
    CHECK(d.active == -1, "Show desktop minimizes every window");
    d.cfg.wallpaper = WALL_SUNSET;
    settings_apply(&d);
    settings_save(&d);
    tick(60);
    shot("17-desktop-sunset");
    d.cfg.wallpaper = WALL_MIDNIGHT;
    settings_apply(&d);
    settings_save(&d);
    tick(60);
    shot("18-desktop-midnight");

    desktop_key(&d, KEY_NEXT);
    CHECK(d.active >= 0, "Next restores a minimized window");
    desktop_shutdown(&d);
    CHECK(d.nwins == 0, "all windows close cleanly");

    /* Restart: settings must load from disk */
    desktop_init(&d);
    CHECK(d.cfg.wallpaper == WALL_MIDNIGHT, "restart loads wallpaper from settings.cfg");
    CHECK(d.cfg.theme == THEME_SLATE, "restart loads theme from settings.cfg");
    CHECK(d.cfg.icon_visible[ICON_README] == 0, "restart keeps the hidden icon");
    CHECK(d.cfg.icon_visible[ICON_MY3DS] == 1, "other icons are still shown");
    tick(60);
    shot("19-desktop-reloaded");
    desktop_shutdown(&d);

    printf("\n%d checks, %d failures\n", checks, fails);
    return fails ? 1 : 0;
}
