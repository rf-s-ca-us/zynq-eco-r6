## ZYNQ ECO R6 onboard J3 OLED, schematic page 12, Bank 35.
## 0.96 inch SSD1306, 128x64. The PL bit-bangs 4-wire SPI with AXI GPIO.
##
## CS is hard-tied to GND on the board. There is no FPGA CS pin.
## Do not add a CS port and do not use a hardware SPI controller.
##
## Factory tutorial header pins U15, P15, W15, and V15 are a different
## connector. They are not the onboard panel. Do not use them here.
##
## Bit map (see firmware/src/board.h):
##   OLED_D0  channel 1 bit 0  SCL
##   OLED_D1  channel 1 bit 1  MOSI / SDA
##   OLED_DC  channel 1 bit 2
##   OLED_RST channel 1 bit 3
##   btn_k1   channel 2 bit 0
##   btn_k2   channel 2 bit 1
##   btn_k3   channel 2 bit 2

set_property PACKAGE_PIN E18 [get_ports {OLED_D0}]
set_property PACKAGE_PIN E19 [get_ports {OLED_D1}]
set_property PACKAGE_PIN H20 [get_ports {OLED_DC}]
set_property PACKAGE_PIN G20 [get_ports {OLED_RST}]

set_property IOSTANDARD LVCMOS33 [get_ports {OLED_D0}]
set_property IOSTANDARD LVCMOS33 [get_ports {OLED_D1}]
set_property IOSTANDARD LVCMOS33 [get_ports {OLED_DC}]
set_property IOSTANDARD LVCMOS33 [get_ports {OLED_RST}]

## TODO: K1 / K2 / K3 package pins.
## This repository does not record confirmed package pins for the three
## keys. The lines below are placeholders only. Do not invent a pin, and
## do not reuse the factory header demo pins. Uncomment one line at a
## time after the R6 schematic net is confirmed, and keep LVCMOS33.
## Firmware reads these as active-low and expects a pull-up.
##
## set_property PACKAGE_PIN <TODO_K1_PKG_PIN> [get_ports {btn_k1}]
## set_property IOSTANDARD LVCMOS33 [get_ports {btn_k1}]
## set_property PULLUP true [get_ports {btn_k1}]
##
## set_property PACKAGE_PIN <TODO_K2_PKG_PIN> [get_ports {btn_k2}]
## set_property IOSTANDARD LVCMOS33 [get_ports {btn_k2}]
## set_property PULLUP true [get_ports {btn_k2}]
##
## set_property PACKAGE_PIN <TODO_K3_PKG_PIN> [get_ports {btn_k3}]
## set_property IOSTANDARD LVCMOS33 [get_ports {btn_k3}]
## set_property PULLUP true [get_ports {btn_k3}]
