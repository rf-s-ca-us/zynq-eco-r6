# ZYNQ ECO R6 onboard OLED firmware

Compilable source draft for Vivado 2026.2 and Vitis Unified 2026.2. It has not been synthesized, implemented, simulated, or flashed. Nothing in this tree programs a board.

The panel is the onboard J3 0.96 inch SSD1306, 128×64, Bank 35. Programmable logic bit-bangs 4-wire SPI through one AXI GPIO (`axi_gpio_oled`). There is no hardware SPI IP: chip-select is hard-tied to GND, so the FPGA cannot drive CS.

Factory tutorial header pins U15, P15, W15, and V15 are not this panel.

## Pin map

| Signal | Package pin | Bank | IOSTANDARD | AXI GPIO |
| --- | --- | --- | --- | --- |
| OLED_D0 (SCL) | E18 | 35 | LVCMOS33 | channel 1 bit 0 |
| OLED_D1 (SDA / MOSI) | E19 | 35 | LVCMOS33 | channel 1 bit 1 |
| OLED_DC | H20 | 35 | LVCMOS33 | channel 1 bit 2 |
| OLED_RST | G20 | 35 | LVCMOS33 | channel 1 bit 3 |
| CS | tied to GND | — | — | no FPGA pin |
| K1, K2, K3 | TODO | — | — | channel 2 bits 0, 1, 2 |

K1/K2/K3 package pins are not recorded in this repository. `hw/constrs/zynq_eco_r6_oled.xdc` leaves them as commented placeholders. Firmware treats a key as pressed when the GPIO bit reads 0. Fill in a confirmed pin and its pull-up before expecting the keys to work on hardware.

The Tcl project part is `xc7z010clg400-1`. The board is named xc7z010-clg400 here, and the speed grade is not recorded, so `-1` is only there to give Vivado a complete part name. DDR and `FIXED_IO` use the processing_system7 IP defaults, which are not a confirmed memory map for this board.

## What it draws

Boot shows three patterns for about 0.5 s each: full white, an 8×8 checkerboard, then a double border with a crosshair. The home page is next: top bar `ZYNQ ECO R6` and `0.1`, then `xc7z010-clg400`, `PL OK` / `PS OK`, uptime, and a heartbeat block.

- K1 switches between home and the BUILD page (`Vitis 2026.2`, `r6-oled 0.1`, `2026-12-05`, page `2/2`).
- K2 reruns the three patterns, then returns to the page that was up.
- K3 toggles SSD1306 color invert.
- 30 s with no key activity starts the five-frame 奶蛙 loop in `src/naiwa_idle_128x64.h`. Frames hold 140 ms. The last frame holds 280 ms. Any key leaves the loop, returns to the previous page, and restarts the 30 s timer. That press does not also change page, rerun the patterns, or toggle invert.

`PL OK` means AXI GPIO init returned success. `PS OK` means this application is running. A network page is not drawn.

## Recreate the project

From the repository root, with Vivado 2026.2 on `PATH`:

```
vivado -mode batch -source hw/scripts/create_project.tcl
```

That writes `hw/vivado/zynq_eco_r6_oled` (gitignored). The script stops after the block design, wrapper, and constraints. It does not launch synthesis or connect a cable. Button ports are unconstrained on purpose. The script downgrades DRC UCIO-1 to a warning so those three ports do not block a later implementation run. The OLED pins stay constrained.

In Vitis Unified 2026.2, create a platform from an XSA you export yourself and add every file in `src/`. The BSP header is expected to define `XPAR_AXI_GPIO_OLED_DEVICE_ID` (or `XPAR_SYSTEM_AXI_GPIO_OLED_DEVICE_ID`). Do not add a `.lic` or license key to this tree.

The software millisecond counter advances by the delay it requested. It is not a hardware timer, and it has not been measured on the board.
