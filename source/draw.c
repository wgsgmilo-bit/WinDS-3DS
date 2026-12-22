// Software RGB565 renderer with a clip rectangle. No 3DS headers, so the
// same code runs in the PC preview.
#include "draw.h"
#include "font8.h"
#include <string.h>

static inline int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

void c_init(Canvas *c, uint16_t *px, int w, int h) {
    c->px = px;
    c->w = w;
    c->h = h;
    c_reset_clip(c);
}

void c_reset_clip(Canvas *c) {
    c->x0 = 0;
    c->y0 = 0;
    c->x1 = c->w;
    c->y1 = c->h;
}

void c_set_clip(Canvas *c, int x, int y, int w, int h) {
    int x0 = clampi(x, 0, c->w);
    int y0 = clampi(y, 0, c->h);
    int x1 = clampi(x + w, 0, c->w);
    int y1 = clampi(y + h, 0, c->h);
    if (x1 < x0) x1 = x0;
    if (y1 < y0) y1 = y0;
    c->x0 = x0;
    c->y0 = y0;
    c->x1 = x1;
    c->y1 = y1;
}

uint16_t c_lerp565(uint16_t a, uint16_t b, int t) {
    if (t <= 0) return a;
    if (t >= 255) return b;
    int ar = (a >> 11) & 31, ag = (a >> 5) & 63, ab = a & 31;
    int br = (b >> 11) & 31, bg = (b >> 5) & 63, bb = b & 31;
    int r = ar + (br - ar) * t / 255;
    int g = ag + (bg - ag) * t / 255;
    int bl = ab + (bb - ab) * t / 255;
    return (uint16_t)((r << 11) | (g << 5) | bl);
}

void c_clear(Canvas *c, uint16_t color) {
    int n = c->w * c->h;
    for (int i = 0; i < n; i++) c->px[i] = color;
}

void c_px(Canvas *c, int x, int y, uint16_t color) {
    if (x < c->x0 || x >= c->x1 || y < c->y0 || y >= c->y1) return;
    c->px[y * c->w + x] = color;
}

void c_blend(Canvas *c, int x, int y, uint16_t color, int alpha) {
    if (alpha <= 0) return;
    if (x < c->x0 || x >= c->x1 || y < c->y0 || y >= c->y1) return;
    if (alpha >= 255) { c->px[y * c->w + x] = color; return; }
    c->px[y * c->w + x] = c_lerp565(c->px[y * c->w + x], color, alpha);
}

void c_rect(Canvas *c, int x, int y, int w, int h, uint16_t color) {
    int x0 = clampi(x, c->x0, c->x1), x1 = clampi(x + w, c->x0, c->x1);
    int y0 = clampi(y, c->y0, c->y1), y1 = clampi(y + h, c->y0, c->y1);
    for (int yy = y0; yy < y1; yy++) {
        uint16_t *row = c->px + yy * c->w;
        for (int xx = x0; xx < x1; xx++) row[xx] = color;
    }
}

void c_rect_blend(Canvas *c, int x, int y, int w, int h, uint16_t color, int alpha) {
    if (alpha <= 0) return;
    if (alpha >= 255) { c_rect(c, x, y, w, h, color); return; }
    int x0 = clampi(x, c->x0, c->x1), x1 = clampi(x + w, c->x0, c->x1);
    int y0 = clampi(y, c->y0, c->y1), y1 = clampi(y + h, c->y0, c->y1);
    for (int yy = y0; yy < y1; yy++)
        for (int xx = x0; xx < x1; xx++)
            c->px[yy * c->w + xx] = c_lerp565(c->px[yy * c->w + xx], color, alpha);
}

void c_round_rect(Canvas *c, int x, int y, int w, int h, int r, uint16_t color) {
    if (w <= 0 || h <= 0) return;
    if (r > w / 2) r = w / 2;
    if (r > h / 2) r = h / 2;
    c_rect(c, x + r, y, w - 2 * r, h, color);
    c_rect(c, x, y + r, r, h - 2 * r, color);
    c_rect(c, x + w - r, y + r, r, h - 2 * r, color);
    for (int k = 0; k < r; k++) {
        // one inner pixel per corner row gives a small square corner cut
        c_rect(c, x + r - 1 - k, y + k, 1, 1, color);
        c_rect(c, x + w - r + k, y + k, 1, 1, color);
        c_rect(c, x + r - 1 - k, y + h - 1 - k, 1, 1, color);
        c_rect(c, x + w - r + k, y + h - 1 - k, 1, 1, color);
    }
}

void c_outline(Canvas *c, int x, int y, int w, int h, int r, uint16_t color) {
    c_round_rect(c, x, y, w, 2, r, color);
    c_round_rect(c, x, y + h - 2, w, 2, r, color);
    c_round_rect(c, x, y + 2, 2, h - 4, r, color);
    c_round_rect(c, x + w - 2, y + 2, 2, h - 4, r, color);
}

void c_disc(Canvas *c, int cx, int cy, int r, uint16_t color) {
    for (int dy = -r; dy <= r; dy++) {
        int span2 = r * r - dy * dy;
        int span = 0;
        while ((span + 1) * (span + 1) <= span2) span++;
        c_rect(c, cx - span, cy + dy, span * 2 + 1, 1, color);
    }
}

void c_ring(Canvas *c, int cx, int cy, int r, int thick, uint16_t color) {
    int inner = r - thick;
    for (int dy = -r; dy <= r; dy++) {
        int outer2 = r * r - dy * dy;
        int outer = 0;
        while ((outer + 1) * (outer + 1) <= outer2) outer++;
        if (inner > 0 && dy > -inner && dy < inner) {
            int inner2 = inner * inner - dy * dy;
            int in = 0;
            while ((in + 1) * (in + 1) <= inner2) in++;
            c_rect(c, cx - outer, cy + dy, outer - in, 1, color);
            c_rect(c, cx + in + 1, cy + dy, outer - in, 1, color);
        } else {
            c_rect(c, cx - outer, cy + dy, outer * 2 + 1, 1, color);
        }
    }
}

void c_line(Canvas *c, int x0, int y0, int x1, int y1, uint16_t color) {
    int dx = x1 - x0, sx = x0 < x1 ? 1 : -1;
    int dy = -(y1 - y0), sy = y0 < y1 ? 1 : -1;
    if (dx < 0) dx = -dx;
    if (dy > 0) dy = -dy;
    int err = dx + dy;
    for (;;) {
        c_px(c, x0, y0, color);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

void c_grad_v(Canvas *c, int x, int y, int w, int h, uint16_t top, uint16_t bottom) {
    for (int i = 0; i < h; i++) {
        int t = h <= 1 ? 0 : i * 255 / (h - 1);
        c_rect(c, x, y + i, w, 1, c_lerp565(top, bottom, t));
    }
}

void c_grad_h(Canvas *c, int x, int y, int w, int h, uint16_t left, uint16_t right) {
    for (int i = 0; i < w; i++) {
        int t = w <= 1 ? 0 : i * 255 / (w - 1);
        c_rect(c, x + i, y, 1, h, c_lerp565(left, right, t));
    }
}

static const uint8_t *glyph(char ch) {
    int i = (unsigned char)ch;
    if (i < 32 || i > 127) i = '?';
    return font8x8[i];
}

void c_text(Canvas *c, int x, int y, const char *s, uint16_t color, int scale) {
    c_text_blend(c, x, y, s, color, scale, 255);
}

void c_text_blend(Canvas *c, int x, int y, const char *s, uint16_t color, int scale, int alpha) {
    if (scale < 1) scale = 1;
    int cx = x;
    for (const char *p = s; *p; p++) {
        const uint8_t *g = glyph(*p);
        for (int row = 0; row < 8; row++) {
            uint8_t bits = g[row];
            for (int col = 0; col < 8; col++) {
                if (bits & (1u << col)) {
                    if (scale == 1) c_blend(c, cx + col, y + row, color, alpha);
                    else c_rect_blend(c, cx + col * scale, y + row * scale, scale, scale, color, alpha);
                }
            }
        }
        cx += 8 * scale;
    }
}

int c_text_w(const char *s, int scale) {
    if (scale < 1) scale = 1;
    return (int)strlen(s) * 8 * scale;
}

void c_text_center(Canvas *c, int cx, int y, const char *s, uint16_t color, int scale) {
    c_text(c, cx - c_text_w(s, scale) / 2, y, s, color, scale);
}

void c_text_clip(Canvas *c, int x, int y, int maxw, const char *s, uint16_t color, int scale) {
    char buf[160];
    int unit = 8 * (scale < 1 ? 1 : scale);
    int max_chars = maxw / unit;
    if (max_chars <= 0) return;
    if (max_chars > 159) max_chars = 159;
    int n = (int)strlen(s);
    if (n <= max_chars) {
        c_text(c, x, y, s, color, scale);
        return;
    }
    if (max_chars <= 3) {
        int k = 0;
        for (; k < max_chars; k++) buf[k] = s[k];
        buf[k] = 0;
        c_text(c, x, y, buf, color, scale);
        return;
    }
    memcpy(buf, s, (size_t)(max_chars - 3));
    buf[max_chars - 3] = '.';
    buf[max_chars - 2] = '.';
    buf[max_chars - 1] = '.';
    buf[max_chars] = 0;
    c_text(c, x, y, buf, color, scale);
}

void c_text_wrap(Canvas *c, int x, int y, int maxw, int max_lines, const char *s, uint16_t color, int scale) {
    int unit = 8 * (scale < 1 ? 1 : scale);
    int max_chars = maxw / unit;
    if (max_chars <= 0) return;
    int line = 0, col = 0;
    int cx = x, cy = y;
    char word[80];
    int wi = 0;
    for (const char *p = s;; p++) {
        int end = (*p == 0);
        if (*p == ' ' || *p == '\n' || end) {
            if (wi > 0) {
                if (col + wi + (col > 0 ? 1 : 0) > max_chars) {
                    line++;
                    col = 0;
                    cx = x;
                    cy += 9 * scale;
                    if (line >= max_lines) return;
                }
                if (col > 0) { cx += 8 * scale; col++; }
                word[wi] = 0;
                c_text(c, cx, cy, word, color, scale);
                cx += wi * 8 * scale;
                col += wi;
                wi = 0;
            }
            if (end) break;
            if (*p == '\n') {
                line++;
                col = 0;
                cx = x;
                cy += 9 * scale;
                if (line >= max_lines) return;
            }
        } else if (wi < 79) {
            word[wi++] = *p;
        }
    }
}
