#include "gfx.h"

#include "font4x7.h"

#include <string.h>

void gfx_clear(uint8_t *fb, int color) {
  memset(fb, color ? 0xFF : 0x00, GFX_BUF_BYTES);
}

void gfx_pixel(uint8_t *fb, int x, int y, int color) {
  if ((unsigned)x >= GFX_WIDTH || (unsigned)y >= GFX_HEIGHT) {
    return;
  }
  unsigned index = ((unsigned)y >> 3) * GFX_WIDTH + (unsigned)x;
  uint8_t mask = (uint8_t)(1u << (y & 7));
  if (color) {
    fb[index] |= mask;
  } else {
    fb[index] = (uint8_t)(fb[index] & (uint8_t)~mask);
  }
}

void gfx_hline(uint8_t *fb, int x, int y, int w, int color) {
  for (int i = 0; i < w; i++) {
    gfx_pixel(fb, x + i, y, color);
  }
}

void gfx_vline(uint8_t *fb, int x, int y, int h, int color) {
  for (int i = 0; i < h; i++) {
    gfx_pixel(fb, x, y + i, color);
  }
}

void gfx_fill_rect(uint8_t *fb, int x, int y, int w, int h, int color) {
  for (int yy = 0; yy < h; yy++) {
    gfx_hline(fb, x, y + yy, w, color);
  }
}

void gfx_rect(uint8_t *fb, int x, int y, int w, int h, int color) {
  if (w <= 0 || h <= 0) {
    return;
  }
  gfx_hline(fb, x, y, w, color);
  gfx_hline(fb, x, y + h - 1, w, color);
  gfx_vline(fb, x, y, h, color);
  gfx_vline(fb, x + w - 1, y, h, color);
}

static void glyph(uint8_t *fb, int x, int y, char c, int color) {
  unsigned index = (c < 32 || c > 126) ? (unsigned)('?' - 32) : (unsigned)(c - 32);
  const uint8_t *rows = font4x7[index];
  for (int row = 0; row < 7; row++) {
    uint8_t bits = rows[row];
    for (int col = 0; col < 4; col++) {
      if ((bits & (uint8_t)(0x8u >> col)) == 0) {
        continue;
      }
      int px = x + col * 2;
      int py = y + row * 2;
      gfx_pixel(fb, px, py, color);
      gfx_pixel(fb, px + 1, py, color);
      gfx_pixel(fb, px, py + 1, color);
      gfx_pixel(fb, px + 1, py + 1, color);
    }
  }
}

int gfx_text_width(const char *s) {
  int n = 0;
  if (s == 0) {
    return 0;
  }
  while (*s++) {
    n++;
  }
  return n * GFX_ADVANCE;
}

void gfx_text(uint8_t *fb, int x, int y, const char *s, int color) {
  if (s == 0) {
    return;
  }
  for (; *s; s++) {
    glyph(fb, x, y, *s, color);
    x += GFX_ADVANCE;
  }
}
