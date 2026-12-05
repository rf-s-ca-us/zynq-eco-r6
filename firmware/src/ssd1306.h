#pragma once

#include <stdint.h>

/* Bit-banged 4-wire SSD1306 on AXI GPIO. CS stays low in hardware.
 * A 128x64 frame is 1024 bytes, page-packed, LSB = top of that page.
 * Returns 0 when the GPIO driver is ready, -1 otherwise.
 */
int ssd1306_init(void);
void ssd1306_fill(int color);
void ssd1306_clear(void);
void ssd1306_blit(const uint8_t *page_packed);
void ssd1306_invert(int on);

/* Raw channel-2 sample. Bit 0 is K1, bit 1 is K2, bit 2 is K3.
 * Active-low: a pressed key reads as 0 until the app inverts it.
 */
uint32_t ssd1306_read_buttons(void);
