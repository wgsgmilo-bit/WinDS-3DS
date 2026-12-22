// Tiny software drawing layer for WinDS. Works on the 3DS and the PC preview.
#pragma once
#include <stdint.h>

typedef struct {
    uint16_t *px;
    int w, h;
    int x0, y0, x1, y1;   // clip rectangle, x1/y1 exclusive
} Canvas;

static inline uint16_t rgb565(int r, int g, int b) {
    return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

void c_init(Canvas *c, uint16_t *px, int w, int h);
void c_set_clip(Canvas *c, int x, int y, int w, int h);
void c_reset_clip(Canvas *c);

void c_clear(Canvas *c, uint16_t color);
void c_px(Canvas *c, int x, int y, uint16_t color);
void c_blend(Canvas *c, int x, int y, uint16_t color, int alpha);
void c_rect(Canvas *c, int x, int y, int w, int h, uint16_t color);
void c_rect_blend(Canvas *c, int x, int y, int w, int h, uint16_t color, int alpha);
void c_round_rect(Canvas *c, int x, int y, int w, int h, int r, uint16_t color);
void c_outline(Canvas *c, int x, int y, int w, int h, int r, uint16_t color);
void c_disc(Canvas *c, int cx, int cy, int r, uint16_t color);
void c_ring(Canvas *c, int cx, int cy, int r, int thick, uint16_t color);
void c_line(Canvas *c, int x0, int y0, int x1, int y1, uint16_t color);
void c_grad_v(Canvas *c, int x, int y, int w, int h, uint16_t top, uint16_t bottom);
void c_grad_h(Canvas *c, int x, int y, int w, int h, uint16_t left, uint16_t right);

void c_text(Canvas *c, int x, int y, const char *s, uint16_t color, int scale);
void c_text_blend(Canvas *c, int x, int y, const char *s, uint16_t color, int scale, int alpha);
int c_text_w(const char *s, int scale);
void c_text_center(Canvas *c, int cx, int y, const char *s, uint16_t color, int scale);
void c_text_clip(Canvas *c, int x, int y, int maxw, const char *s, uint16_t color, int scale);
void c_text_wrap(Canvas *c, int x, int y, int maxw, int max_lines, const char *s, uint16_t color, int scale);

uint16_t c_lerp565(uint16_t a, uint16_t b, int t);
