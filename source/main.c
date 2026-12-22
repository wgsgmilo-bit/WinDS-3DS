// WinDS 95 - Nintendo 3DS entry point (libctru).
// Top screen: 400x240 RGB565 desktop. Bottom screen: a 0.8x touch mirror
// (320x192) plus four large touch buttons (Start, Desktop, Close, Next).
#include <3ds.h>
#include <string.h>
#include "ui.h"

static uint16_t top_px[SCR_W * SCR_H];
static uint16_t bot_px[BOT_W * BOT_H];
static Desktop desk;

// The 3DS screens are portrait panels turned 90 degrees: the framebuffer is
// 240 pixels wide and 400 (top) or 320 (bottom) tall. Each screen column goes
// into one buffer row, bottom pixel first.
static void blit_rotated(const uint16_t *src, int w, int h, uint16_t *fb) {
    for (int x = 0; x < w; x++) {
        const uint16_t *col = src + x;
        uint16_t *dst = fb + x * 240;
        for (int y = 0; y < h; y++) dst[239 - y] = col[y * w];
    }
}

static uint16_t *lock_fb(gfxScreen_t screen, gfx3dSide_t side) {
    uint16_t *fb = NULL;
    for (int attempt = 0; attempt < 3 && !fb; attempt++) {
        fb = (uint16_t *)gfxGetFramebuffer(screen, side, NULL, NULL);
        if (!fb) gspWaitForVBlank();
    }
    return fb;
}

static void present(const Canvas *top, const Canvas *bot) {
    uint16_t *tfb = lock_fb(GFX_TOP, GFX_LEFT);
    uint16_t *bfb = lock_fb(GFX_BOTTOM, GFX_LEFT);
    if (tfb) blit_rotated(top->px, top->w, top->h, tfb);
    if (bfb) blit_rotated(bot->px, bot->w, bot->h, bfb);
    gfxFlushBuffers();
    gfxSwapBuffers();
    gspWaitForVBlank();
}

static int strip_button(int px, int py) {
    if (py < TOUCH_H) return -1;
    for (int i = 0; i < 4; i++) {
        int bx = 4 + i * 79;
        if (px >= bx && px < bx + 75) return i;
    }
    return -1;
}

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;

    gfxInitDefault();
    gfxSetScreenFormat(GFX_TOP, GSP_RGB565_OES);
    gfxSetScreenFormat(GFX_BOTTOM, GSP_RGB565_OES);
    gfxSwapBuffersGpu();
    gspWaitForVBlank();

    Canvas top, bot;
    c_init(&top, top_px, SCR_W, SCR_H);
    c_init(&bot, bot_px, BOT_W, BOT_H);
    desktop_init(&desk);

    u64 last = osGetTime();
    s64 hz = osGetTimeRef().sysclock_hz;
    if (hz < 1000000) hz = SYSCLOCK_ARM11;
    u64 ms_div = (u64)(hz / 1000);
    if (ms_div == 0) ms_div = 1;

    int touch_active = 0;
    int touch_in_mirror = 0;
    int touch_x = 0, touch_y = 0;
    int need_present = 1;

    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown();
        u32 held = hidKeysHeld();
        touchPosition tp;
        hidTouchRead(&tp);
        circlePosition pad;
        hidCircleRead(&pad);

        u64 now = osGetTime();
        float dt = (float)((double)(now - last) / (double)hz);
        last = now;
        if (dt <= 0.0f || dt > 0.1f) dt = 1.0f / 60.0f;
        long now_ms = (long)(now / ms_div);

        int touching = (held & KEY_TOUCH) != 0;
        if (touching) {
            int px = tp.px, py = tp.py;
            int sb = strip_button(px, py);
            if (sb >= 0) {
                if (!touch_active || touch_in_mirror) {
                    desktop_strip(&desk, sb);
                    touch_active = 1;
                    touch_in_mirror = 0;
                }
            } else {
                int lx = px * SCR_W / BOT_W;
                int ly = py * SCR_H / TOUCH_H;
                if (lx > SCR_W - 1) lx = SCR_W - 1;
                if (ly > SCR_H - 1) ly = SCR_H - 1;
                if (!touch_active) desktop_pointer_down(&desk, lx, ly);
                else if (touch_in_mirror) desktop_pointer_move(&desk, lx, ly);
                else desktop_pointer_down(&desk, lx, ly);
                touch_active = 1;
                touch_in_mirror = 1;
                touch_x = lx;
                touch_y = ly;
            }
        } else if (touch_active) {
            if (touch_in_mirror) desktop_pointer_up(&desk, touch_x, touch_y);
            touch_active = 0;
            touch_in_mirror = 0;
        }

        if (down & KEY_A) desktop_click(&desk);
        if (down & KEY_B) desktop_key(&desk, KEY_BACK);
        if (down & KEY_X) desktop_key(&desk, KEY_STARTMENU);
        if (down & KEY_Y) desktop_key(&desk, KEY_NEXT);
        if (down & KEY_L) desktop_key(&desk, KEY_PREV);
        if (down & KEY_R) desktop_key(&desk, KEY_NEXT);
        if (down & KEY_SELECT) desktop_key(&desk, KEY_SHOWDESKTOP);
        if (down & KEY_START) desktop_key(&desk, KEY_SHUTDOWN);

        float ax = (float)pad.dx / 156.0f;
        float ay = (float)pad.dy / 156.0f;
        if (ax > 1.0f) ax = 1.0f;
        if (ax < -1.0f) ax = -1.0f;
        if (ay > 1.0f) ay = 1.0f;
        if (ay < -1.0f) ay = -1.0f;
        if (ax > -0.14f && ax < 0.14f) ax = 0.0f;
        if (ay > -0.14f && ay < 0.14f) ay = 0.0f;
        if (held & KEY_DRIGHT) ax += 0.85f;
        if (held & KEY_DLEFT) ax -= 0.85f;
        if (held & KEY_DDOWN) ay += 0.85f;
        if (held & KEY_DUP) ay -= 0.85f;
        if (ax > 1.0f) ax = 1.0f;
        if (ax < -1.0f) ax = -1.0f;
        if (ay > 1.0f) ay = 1.0f;
        if (ay < -1.0f) ay = -1.0f;

        desktop_update(&desk, dt, ax, ay, now_ms);
        if (desk.quit) break;

        if (desk.dirty || need_present) {
            desktop_draw_top(&desk, &top);
            desktop_draw_bottom(&top, &bot);
            present(&top, &bot);
            desk.dirty = 0;
            need_present = 0;
        } else {
            gspWaitForVBlank();
        }
    }

    desktop_shutdown(&desk);
    gfxExit();
    return 0;
}
