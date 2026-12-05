# Recreate the Vivado 2026.2 project for the ZYNQ ECO R6 onboard OLED.
#
#   vivado -mode batch -source hw/scripts/create_project.tcl
#
# The script builds a block design and writes a project under hw/vivado/.
# It does not synthesize, implement, simulate, export an XSA, or program
# a device. CS is tied to GND on the board, so the design has no SPI IP;
# firmware bit-bangs D0/D1/DC/RST through axi_gpio_oled.
#
# Speed grade: this repo names the device xc7z010-clg400 and does not
# record a speed grade. The project uses xc7z010clg400-1 so Vivado has a
# complete part. Change `part` if the board is screened differently.
# DDR/FIXED_IO use the processing_system7 IP defaults. Those defaults are
# not a confirmed memory map for this board.

set part xc7z010clg400-1
set proj_name zynq_eco_r6_oled

set script_dir [file dirname [file normalize [info script]]]
set repo_root [file normalize ${script_dir}/../..]
set proj_dir [file normalize ${repo_root}/hw/vivado/${proj_name}]
set xdc [file normalize ${repo_root}/hw/constrs/zynq_eco_r6_oled.xdc]

if {![file exists $xdc]} {
  puts "ERROR: constraints not found: $xdc"
  exit 1
}

create_project ${proj_name} ${proj_dir} -part ${part} -force
set_property target_language Verilog [current_project]

add_files -fileset constrs_1 -norecurse $xdc

create_bd_design system

create_bd_cell -type ip -vlnv xilinx.com:ip:processing_system7 processing_system7_0
set_property -dict [list \
  CONFIG.PCW_USE_M_AXI_GP0 {1} \
  CONFIG.PCW_EN_CLK0_PORT {1} \
  CONFIG.PCW_EN_RST0_PORT {1} \
  CONFIG.PCW_FPGA0_PERIPHERAL_FREQMHZ {50} \
] [get_bd_cells processing_system7_0]

# Dedicated PS pins. Not board-preset timing.
create_bd_intf_port -mode Master -vlnv xilinx.com:interface:ddrx_rtl:1.0 DDR
create_bd_intf_port -mode Master -vlnv xilinx.com:display_processing_system7:fixedio_rtl:1.0 FIXED_IO
connect_bd_intf_net [get_bd_intf_pins processing_system7_0/DDR] [get_bd_intf_ports DDR]
connect_bd_intf_net [get_bd_intf_pins processing_system7_0/FIXED_IO] [get_bd_intf_ports FIXED_IO]

create_bd_cell -type ip -vlnv xilinx.com:ip:proc_sys_reset rst_ps7_0_50M
create_bd_cell -type ip -vlnv xilinx.com:ip:axi_interconnect axi_interconnect_0
set_property -dict [list CONFIG.NUM_SI {1} CONFIG.NUM_MI {1}] [get_bd_cells axi_interconnect_0]

# Channel 1: 4 outputs, D0 D1 DC RST. Channel 2: 3 inputs, K1 K2 K3.
# No SPI IP. CS cannot be driven (it is tied to GND on the PCB).
create_bd_cell -type ip -vlnv xilinx.com:ip:axi_gpio axi_gpio_oled
set_property -dict [list \
  CONFIG.C_GPIO_WIDTH {4} \
  CONFIG.C_ALL_OUTPUTS {1} \
  CONFIG.C_ALL_INPUTS {0} \
  CONFIG.C_DOUT_DEFAULT {0x00000000} \
  CONFIG.C_IS_DUAL {1} \
  CONFIG.C_GPIO2_WIDTH {3} \
  CONFIG.C_ALL_INPUTS_2 {1} \
  CONFIG.C_ALL_OUTPUTS_2 {0} \
  CONFIG.C_INTERRUPT_PRESENT {0} \
] [get_bd_cells axi_gpio_oled]

connect_bd_net [get_bd_pins processing_system7_0/FCLK_CLK0] \
  [get_bd_pins processing_system7_0/M_AXI_GP0_ACLK]
connect_bd_net [get_bd_pins processing_system7_0/FCLK_CLK0] \
  [get_bd_pins rst_ps7_0_50M/slowest_sync_clk]
connect_bd_net [get_bd_pins processing_system7_0/FCLK_RESET0_N] \
  [get_bd_pins rst_ps7_0_50M/ext_reset_in]
connect_bd_net [get_bd_pins processing_system7_0/FCLK_CLK0] \
  [get_bd_pins axi_interconnect_0/ACLK]
connect_bd_net [get_bd_pins processing_system7_0/FCLK_CLK0] \
  [get_bd_pins axi_interconnect_0/S00_ACLK]
connect_bd_net [get_bd_pins processing_system7_0/FCLK_CLK0] \
  [get_bd_pins axi_interconnect_0/M00_ACLK]
connect_bd_net [get_bd_pins processing_system7_0/FCLK_CLK0] \
  [get_bd_pins axi_gpio_oled/s_axi_aclk]

connect_bd_net [get_bd_pins rst_ps7_0_50M/interconnect_aresetn] \
  [get_bd_pins axi_interconnect_0/ARESETN]
connect_bd_net [get_bd_pins rst_ps7_0_50M/peripheral_aresetn] \
  [get_bd_pins axi_interconnect_0/S00_ARESETN]
connect_bd_net [get_bd_pins rst_ps7_0_50M/peripheral_aresetn] \
  [get_bd_pins axi_interconnect_0/M00_ARESETN]
connect_bd_net [get_bd_pins rst_ps7_0_50M/peripheral_aresetn] \
  [get_bd_pins axi_gpio_oled/s_axi_aresetn]

connect_bd_intf_net [get_bd_intf_pins processing_system7_0/M_AXI_GP0] \
  [get_bd_intf_pins axi_interconnect_0/S00_AXI]
connect_bd_intf_net [get_bd_intf_pins axi_interconnect_0/M00_AXI] \
  [get_bd_intf_pins axi_gpio_oled/S_AXI]

# Slice the output bus so the XDC can name each OLED net.
foreach {name bit} {OLED_D0 0 OLED_D1 1 OLED_DC 2 OLED_RST 3} {
  set cell slice_${name}
  create_bd_cell -type ip -vlnv xilinx.com:ip:xlslice ${cell}
  set_property -dict [list \
    CONFIG.DIN_WIDTH {4} \
    CONFIG.DIN_FROM ${bit} \
    CONFIG.DIN_TO ${bit} \
    CONFIG.DOUT_WIDTH {1} \
  ] [get_bd_cells ${cell}]
  connect_bd_net [get_bd_pins axi_gpio_oled/gpio_io_o] [get_bd_pins ${cell}/Din]
  create_bd_port -dir O ${name}
  connect_bd_net [get_bd_pins ${cell}/Dout] [get_bd_ports ${name}]
}

create_bd_cell -type ip -vlnv xilinx.com:ip:xlconcat xlconcat_btn
set_property -dict [list \
  CONFIG.NUM_PORTS {3} \
  CONFIG.IN0_WIDTH {1} \
  CONFIG.IN1_WIDTH {1} \
  CONFIG.IN2_WIDTH {1} \
] [get_bd_cells xlconcat_btn]

# In0 is the LSB and is K1. Package pins are still TODO in the XDC.
create_bd_port -dir I btn_k1
create_bd_port -dir I btn_k2
create_bd_port -dir I btn_k3
connect_bd_net [get_bd_ports btn_k1] [get_bd_pins xlconcat_btn/In0]
connect_bd_net [get_bd_ports btn_k2] [get_bd_pins xlconcat_btn/In1]
connect_bd_net [get_bd_ports btn_k3] [get_bd_pins xlconcat_btn/In2]
connect_bd_net [get_bd_pins xlconcat_btn/dout] [get_bd_pins axi_gpio_oled/gpio2_io_i]

assign_bd_address
set gpio_segs {}
foreach seg [get_bd_addr_segs] {
  if {[string match -nocase *axi_gpio_oled* $seg]} {
    lappend gpio_segs $seg
  }
}
if {[llength $gpio_segs] != 1} {
  puts "ERROR: expected one address segment for axi_gpio_oled, got: $gpio_segs"
  close_project
  exit 1
}
set_property range 64K [lindex $gpio_segs 0]
set_property offset 0x41200000 [lindex $gpio_segs 0]
puts "INFO: [lindex $gpio_segs 0] offset [get_property offset [lindex $gpio_segs 0]]"

if {[catch {validate_bd_design} verr]} {
  puts "ERROR: validate_bd_design failed:\n$verr"
  close_project
  exit 1
}

regenerate_bd_layout
save_bd_design

set bd [get_files system.bd]
make_wrapper -files $bd -top -import
set_property top system_wrapper [current_fileset]
update_compile_order -fileset sources_1

# btn_k* are intentionally unconstrained until their package pins are
# confirmed. OLED pins stay fully constrained. Downgrade only UCIO-1 so
# a later implementation run is not blocked by those three ports.
if {[catch {set_property SEVERITY {Warning} [get_drc_checks UCIO-1]} drc_err]} {
  puts "WARNING: could not downgrade UCIO-1 (${drc_err}). btn_k1/btn_k2/btn_k3 still have no package pin."
}

puts "INFO: created ${proj_dir}"
puts "INFO: top is system_wrapper. No synthesis, implementation, or program was run."
close_project
