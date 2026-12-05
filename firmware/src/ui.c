#include "ui.h"

#include "board.h"
#include "gfx.h"

#include <stdio.h>

/* Four 16px bands. Glyphs are 14px tall, so each band keeps a 1px margin. */

static void band_text(uint8_t *fb, int band, int x, const char *s, int color) {
  gfx_text(fb, x, band * 16 + 1, s, color);
}

void ui_draw_post_full(uint8_t *fb) {
  gfx_clear(fb, 1);
}

void ui_draw_post_checker(uint8_t *fb) {
  gfx_clear(fb, 0);
  for (int y = 0; y < GFX_HEIGHT; y++) {
    for (int x = 0; x < GFX_WIDTH; x++) {
      int on = (((x >> 3) ^ (y >> 3)) & 1) == 0;
      if (on) {
        gfx_pixel(fb, x, y, 1);
      }
    }
  }
}

void ui_draw_post_frame(uint8_t *fb) {
  gfx_clear(fb, 0);
  gfx_rect(fb, 0, 0, GFX_WIDTH, GFX_HEIGHT, 1);
  gfx_rect(fb, 2, 2, GFX_WIDTH - 4, GFX_HEIGHT - 4, 1);

  /* Crosshair stops short of the inner border. The hub is 4x4, centered. */
  gfx_hline(fb, 6, 31, 56, 1);
  gfx_hline(fb, 66, 31, 56, 1);
  gfx_vline(fb, 63, 6, 24, 1);
  gfx_vline(fb, 63, 34, 24, 1);
  gfx_fill_rect(fb, 62, 30, 4, 4, 1);
}

void ui_draw_home(uint8_t *fb, uint32_t uptime_s, int heartbeat_on, int pl_ok,
                  int ps_ok) {
  char up[16];
  uint32_t hours = uptime_s / 3600u;
  uint32_t mins = (uptime_s / 60u) % 60u;
  uint32_t secs = uptime_s % 60u;
  const char *pl = pl_ok ? "PL OK" : "PL --";
  const char *ps = ps_ok ? "PS OK" : "PS --";

  if (hours > 99u) {
    hours = 99u;
  }
  snprintf(up, sizeof up, "UP %02u:%02u:%02u", (unsigned)hours, (unsigned)mins,
           (unsigned)secs);

  gfx_clear(fb, 0);
  gfx_fill_rect(fb, 0, 0, GFX_WIDTH, 16, 1);
  band_text(fb, 0, 1, BOARD_NAME, 0);
  gfx_text(fb, GFX_WIDTH - gfx_text_width(FW_VERSION) - 1, 1, FW_VERSION, 0);

  band_text(fb, 1, 4, CHIP_NAME, 1);
  band_text(fb, 2, 2, pl, 1);
  gfx_text(fb, GFX_WIDTH - gfx_text_width(ps) - 2, 33, ps, 1);
  band_text(fb, 3, 2, up, 1);

  if (heartbeat_on) {
    gfx_fill_rect(fb, 116, 52, 10, 10, 1);
  }
}

void ui_draw_build(uint8_t *fb) {
  gfx_clear(fb, 0);
  gfx_fill_rect(fb, 0, 0, GFX_WIDTH, 16, 1);
  band_text(fb, 0, 1, BUILD_BANNER, 0);
  gfx_text(fb, GFX_WIDTH - gfx_text_width(BUILD_PAGE) - 1, 1, BUILD_PAGE, 0);
  band_text(fb, 1, 4, BUILD_TOOL, 1);
  band_text(fb, 2, 4, BUILD_ID, 1);
  band_text(fb, 3, 4, BUILD_DATE, 1);
}
