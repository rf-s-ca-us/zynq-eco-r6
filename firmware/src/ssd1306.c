#include "ssd1306.h"

#include "board.h"

#include "sleep.h"
#include "xgpio.h"
#include "xparameters.h"
#include "xstatus.h"

#if defined(XPAR_AXI_GPIO_OLED_DEVICE_ID)
#define OLED_GPIO_DEVICE_ID XPAR_AXI_GPIO_OLED_DEVICE_ID
#elif defined(XPAR_SYSTEM_AXI_GPIO_OLED_DEVICE_ID)
#define OLED_GPIO_DEVICE_ID XPAR_SYSTEM_AXI_GPIO_OLED_DEVICE_ID
#else
#error "axi_gpio_oled is missing from xparameters.h. Export an XSA from the project hw/scripts/create_project.tcl creates, then regenerate the Vitis platform."
#endif

#define OLED_PIN_D0 (1u << OLED_BIT_D0)
#define OLED_PIN_D1 (1u << OLED_BIT_D1)
#define OLED_PIN_DC (1u << OLED_BIT_DC)
#define OLED_PIN_RST (1u << OLED_BIT_RST)

#define SSD1306_BYTES (128u * 64u / 8u)

static XGpio oled_gpio;
static uint32_t oled_latch;
static int oled_ready;

static void oled_stretch(void) {
  for (volatile int i = 0; i < OLED_SPI_STRETCH; i++) {
  }
}

static void oled_commit(void) {
  XGpio_DiscreteWrite(&oled_gpio, OLED_GPIO_CHANNEL, oled_latch);
}

static void oled_set(uint32_t mask, int high) {
  if (high) {
    oled_latch |= mask;
  } else {
    oled_latch &= ~mask;
  }
  oled_commit();
}

/* Mode 0: change D1 only while D0 is low. The panel samples D1 on the
 * rising edge of D0. CS is strapped low, so there is no select edge.
 */
static void spi_byte(uint8_t value) {
  for (int bit = 7; bit >= 0; bit--) {
    oled_latch &= ~(OLED_PIN_D0 | OLED_PIN_D1);
    if ((value >> bit) & 1) {
      oled_latch |= OLED_PIN_D1;
    }
    oled_commit();
    oled_stretch();
    oled_latch |= OLED_PIN_D0;
    oled_commit();
    oled_stretch();
  }
  oled_set(OLED_PIN_D0, 0);
}

static void write_cmd(uint8_t cmd) {
  oled_set(OLED_PIN_DC, 0);
  spi_byte(cmd);
}

static void write_data_byte(uint8_t data) {
  oled_set(OLED_PIN_DC, 1);
  spi_byte(data);
}

static void set_full_window(void) {
  write_cmd(0x21);
  write_cmd(0x00);
  write_cmd(0x7F);
  write_cmd(0x22);
  write_cmd(0x00);
  write_cmd(0x07);
}

static void reset_panel(void) {
  oled_set(OLED_PIN_RST, 0);
  usleep(OLED_RESET_US);
  oled_set(OLED_PIN_RST, 1);
  usleep(OLED_RESET_US);
}

int ssd1306_init(void) {
  int status = XGpio_Initialize(&oled_gpio, OLED_GPIO_DEVICE_ID);
  if (status != XST_SUCCESS) {
    oled_ready = 0;
    return -1;
  }

  XGpio_SetDataDirection(&oled_gpio, OLED_GPIO_CHANNEL, 0x0u);
  XGpio_SetDataDirection(&oled_gpio, BTN_GPIO_CHANNEL, 0x7u);
  oled_latch = 0;
  oled_commit();
  oled_ready = 1;

  reset_panel();

  /* 128x64 panel setup. Segment remap 0xA1 and COM scan 0xC8 match the
   * usual 0.96 inch module orientation. Charge-pump enable matches modules
   * that have no external pump. Neither choice has been checked against
   * the R6 schematic.
   */
  static const uint8_t setup[] = {
      0xAE, 0xD5, 0x80, 0xA8, 0x3F, 0xD3, 0x00, 0x40, 0x8D, 0x14, 0x20,
      0x00, 0xA1, 0xC8, 0xDA, 0x12, 0x81, 0xCF, 0xD9, 0xF1, 0xDB, 0x40,
      0xA4, 0xA6, 0x2E,
  };
  for (unsigned i = 0; i < sizeof setup; i++) {
    write_cmd(setup[i]);
  }

  ssd1306_clear();
  write_cmd(0xAF);
  return 0;
}

void ssd1306_fill(int color) {
  if (!oled_ready) {
    return;
  }
  uint8_t byte = color ? 0xFFu : 0x00u;
  set_full_window();
  for (unsigned i = 0; i < SSD1306_BYTES; i++) {
    write_data_byte(byte);
  }
}

void ssd1306_clear(void) {
  ssd1306_fill(0);
}

void ssd1306_blit(const uint8_t *page_packed) {
  if (!oled_ready || page_packed == 0) {
    return;
  }
  set_full_window();
  for (unsigned i = 0; i < SSD1306_BYTES; i++) {
    write_data_byte(page_packed[i]);
  }
}

void ssd1306_invert(int on) {
  if (!oled_ready) {
    return;
  }
  /* Controller invert. The framebuffer stays in logical colors. */
  write_cmd(on ? 0xA7 : 0xA6);
}

uint32_t ssd1306_read_buttons(void) {
  if (!oled_ready) {
    return 0x7u;
  }
  return XGpio_DiscreteRead(&oled_gpio, BTN_GPIO_CHANNEL);
}
