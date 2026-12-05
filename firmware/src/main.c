#include "board.h"
#include "gfx.h"
#include "naiwa_idle_128x64.h"
#include "ssd1306.h"
#include "ui.h"

#include "sleep.h"

#include <stddef.h>
#include <stdint.h>

_Static_assert(NAIWA_IDLE_WIDTH == GFX_WIDTH, "screensaver width");
_Static_assert(NAIWA_IDLE_HEIGHT == GFX_HEIGHT, "screensaver height");
_Static_assert(NAIWA_IDLE_FRAMES == 5, "screensaver is a 5-frame loop");
_Static_assert(sizeof(naiwa_idle) == (size_t)NAIWA_IDLE_FRAMES * GFX_BUF_BYTES,
               "frames are 128x64 page-packed");
_Static_assert(NAIWA_IDLE_TIMEOUT_MS == 30000, "idle timeout");
_Static_assert(NAIWA_IDLE_FRAME_MS == 140, "idle frame time");

typedef enum { PAGE_HOME = 0, PAGE_BUILD = 1 } page_t;

static page_t page = PAGE_HOME;
static page_t page_before_idle = PAGE_HOME;
static int in_saver;
static int inverted;
static int saver_frame;
static uint32_t saver_due_ms;
static uint32_t last_activity_ms;
static int ui_dirty = 1;

static uint32_t key_stable;
static uint32_t key_last_sample;
static uint32_t key_stable_since;
static int keys_armed;

static uint32_t saver_hold_ms(int frame) {
  if (frame == NAIWA_IDLE_FRAMES - 1) {
    return (uint32_t)NAIWA_IDLE_FRAME_MS * 2u; /* 280 ms on the last frame */
  }
  return (uint32_t)NAIWA_IDLE_FRAME_MS;
}

static void hold_ms(uint32_t *now_ms, uint32_t ms) {
  uint32_t start = *now_ms;
  while ((*now_ms - start) < ms) {
    usleep(KEY_TICK_MS * 1000u);
    *now_ms += KEY_TICK_MS;
  }
}

static void run_post(uint8_t *fb, uint32_t *now_ms) {
  ui_draw_post_full(fb);
  ssd1306_blit(fb);
  hold_ms(now_ms, POST_HOLD_MS);

  ui_draw_post_checker(fb);
  ssd1306_blit(fb);
  hold_ms(now_ms, POST_HOLD_MS);

  ui_draw_post_frame(fb);
  ssd1306_blit(fb);
  hold_ms(now_ms, POST_HOLD_MS);
}

/* Debounced press edges. A 1 bit means that key went down.
 * The level present when the scanner first arms is not an edge, so a
 * key held through reset does not change pages by itself.
 * Edges during the POST holds are not scanned.
 */
static uint32_t poll_keys(uint32_t now_ms) {
  uint32_t raw = ssd1306_read_buttons() & 0x7u;
  uint32_t pressed = BTN_ACTIVE_LOW ? (uint32_t)(~raw & 0x7u) : raw;

  if (pressed != key_last_sample) {
    key_last_sample = pressed;
    key_stable_since = now_ms;
    return 0;
  }
  if ((now_ms - key_stable_since) < KEY_DEBOUNCE_MS) {
    return 0;
  }
  if (!keys_armed) {
    key_stable = pressed;
    keys_armed = 1;
    return 0;
  }
  uint32_t edges = pressed & ~key_stable;
  key_stable = pressed;
  return edges;
}

static void enter_saver(uint32_t now_ms) {
  in_saver = 1;
  page_before_idle = page;
  saver_frame = 0;
  saver_due_ms = now_ms + saver_hold_ms(0);
  ssd1306_blit(naiwa_idle[0]);
}

static void draw_page(uint8_t *fb, uint32_t now_ms, int pl_ok, int ps_ok) {
  if (page == PAGE_BUILD) {
    ui_draw_build(fb);
  } else {
    int heartbeat_on = ((now_ms / HEARTBEAT_MS) & 1u) == 0u;
    ui_draw_home(fb, now_ms / 1000u, heartbeat_on, pl_ok, ps_ok);
  }
  ssd1306_blit(fb);
  ui_dirty = 0;
}

int main(void) {
  uint8_t fb[GFX_BUF_BYTES];
  uint32_t now_ms = 0;
  int pl_ok = (ssd1306_init() == 0);
  int ps_ok = 1;
  int heartbeat_drawn = -1;
  uint32_t second_drawn = 0xFFFFFFFFu;

  if (pl_ok) {
    run_post(fb, &now_ms);
  }
  last_activity_ms = now_ms;
  page = PAGE_HOME;
  ui_dirty = 1;

  for (;;) {
    if (!pl_ok) {
      usleep(100000);
      continue;
    }

    uint32_t edges = poll_keys(now_ms);
    int active = edges || key_stable;
    if (active) {
      last_activity_ms = now_ms;
    }
    if (edges) {
      if (in_saver) {
        in_saver = 0;
        page = page_before_idle;
        ui_dirty = 1;
      } else {
        if (edges & (1u << BTN_BIT_K1)) {
          page = (page == PAGE_HOME) ? PAGE_BUILD : PAGE_HOME;
          ui_dirty = 1;
        }
        if (edges & (1u << BTN_BIT_K2)) {
          run_post(fb, &now_ms);
          last_activity_ms = now_ms;
          ui_dirty = 1;
        }
        if (edges & (1u << BTN_BIT_K3)) {
          inverted = !inverted;
          ssd1306_invert(inverted);
        }
      }
    }

    if (!in_saver && (now_ms - last_activity_ms) >= (uint32_t)NAIWA_IDLE_TIMEOUT_MS) {
      enter_saver(now_ms);
    }

    if (in_saver) {
      if (now_ms >= saver_due_ms) {
        saver_frame = (saver_frame + 1) % NAIWA_IDLE_FRAMES;
        ssd1306_blit(naiwa_idle[saver_frame]);
        saver_due_ms = now_ms + saver_hold_ms(saver_frame);
      }
    } else if (page == PAGE_HOME) {
      int heartbeat_on = ((now_ms / HEARTBEAT_MS) & 1u) == 0u;
      uint32_t second = now_ms / 1000u;
      if (ui_dirty || heartbeat_on != heartbeat_drawn || second != second_drawn) {
        draw_page(fb, now_ms, pl_ok, ps_ok);
        heartbeat_drawn = heartbeat_on;
        second_drawn = second;
      }
    } else if (ui_dirty) {
      draw_page(fb, now_ms, pl_ok, ps_ok);
    }

    usleep(KEY_TICK_MS * 1000u);
    now_ms += KEY_TICK_MS;
  }
}
