#pragma once

/* ZYNQ ECO R6 onboard J3 OLED. Package pins live in the XDC.
 * Channel numbers are Xilinx AXI GPIO channels (1 and 2), not package pins.
 *
 *   channel 1 bit 0  OLED_D0  E18  SCL
 *   channel 1 bit 1  OLED_D1  E19  MOSI / SDA
 *   channel 1 bit 2  OLED_DC  H20
 *   channel 1 bit 3  OLED_RST G20
 *   CS is hard-tied to GND. There is no FPGA CS bit.
 *
 *   channel 2 bit 0  K1
 *   channel 2 bit 1  K2
 *   channel 2 bit 2  K3
 * K1/K2/K3 package pins are TODO in the XDC. Reads are active-low.
 */

#define OLED_GPIO_CHANNEL 1u
#define OLED_BIT_D0 0u
#define OLED_BIT_D1 1u
#define OLED_BIT_DC 2u
#define OLED_BIT_RST 3u

#define BTN_GPIO_CHANNEL 2u
#define BTN_BIT_K1 0u
#define BTN_BIT_K2 1u
#define BTN_BIT_K3 2u

/* Pressed reads as 0. Change this only together with the board wiring. */
#define BTN_ACTIVE_LOW 1

/* Empty iterations between SPI edges. AXI GPIO writes already slow the
 * clock; this is only a knob. Not measured on the panel. */
#define OLED_SPI_STRETCH 4

/* SSD1306 reset is specified in microseconds. Hold it longer in this draft. */
#define OLED_RESET_US 10000u

#define BOARD_NAME "ZYNQ ECO R6"
#define FW_VERSION "0.1"
#define CHIP_NAME "xc7z010-clg400"
#define BUILD_BANNER "BUILD"
#define BUILD_PAGE "2/2"
#define BUILD_TOOL "Vitis 2026.2"
#define BUILD_ID "r6-oled 0.1"
#define BUILD_DATE "2026-12-05"

#define POST_HOLD_MS 500u
#define HEARTBEAT_MS 500u
#define KEY_DEBOUNCE_MS 20u
#define KEY_TICK_MS 5u
