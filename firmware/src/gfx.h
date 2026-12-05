#pragma once

#include <stdint.h>

#define GFX_WIDTH 128
#define GFX_HEIGHT 64
#define GFX_BUF_BYTES (GFX_WIDTH * GFX_HEIGHT / 8)

/* Page-packed framebuffer. Byte (y / 8) * 128 + x, bit (y % 8), LSB on top. */

void gfx_clear(uint8_t *fb, int color);
void gfx_pixel(uint8_t *fb, int x, int y, int color);
void gfx_hline(uint8_t *fb, int x, int y, int w, int color);
void gfx_vline(uint8_t *fb, int x, int y, int h, int color);
void gfx_fill_rect(uint8_t *fb, int x, int y, int w, int h, int color);
void gfx_rect(uint8_t *fb, int x, int y, int w, int h, int color);

/* 4x7 glyphs drawn at 2x, so each character cell is 8x14. */
#define GFX_ADVANCE 8

int gfx_text_width(const char *s);
void gfx_text(uint8_t *fb, int x, int y, const char *s, int color);
