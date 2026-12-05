#pragma once

#include <stdint.h>

void ui_draw_post_full(uint8_t *fb);
void ui_draw_post_checker(uint8_t *fb);
void ui_draw_post_frame(uint8_t *fb);
void ui_draw_home(uint8_t *fb, uint32_t uptime_s, int heartbeat_on, int pl_ok,
                  int ps_ok);
void ui_draw_build(uint8_t *fb);
