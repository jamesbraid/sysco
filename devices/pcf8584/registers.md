<!-- generated from devices/pcf8584/registers.toml by defs-gen - do not edit, change the source -->
<!-- SPDX-License-Identifier: BSD-3-Clause -->
<!-- defs-gen 5 -->
<!-- input sha256 3b950a7a31c559e35244f804495f821c5383fc950c4e87a4a6e8f9e6e9041157 -->

# control bits and clock-control fields of the PCF8584 I2C-bus controller

Bit values and field codes of the Philips PCD8584 / PCF8584 I2C-bus controller, the part each Hub
uses to reach the module system controller on the management bus. The register selection is set by
control bits, not by offsets, so the table of selections is in devices/pcf8584/README.md. Each value is the
chip's public register layout as summarised in the source notes; the values were checked against the Philips product
specification of 21 Oct 1997 (tables 2 to 5); the chip meanings stay inferred. The values the Hub driver uses (the control-bit and status-bit
values, and 12 MHz with 90 kHz) are the driver's own constants, established from the IRIX source; no
shipped binary was read for them.

Unit `pcf8584`, macro prefix `PCF8584`.
Default source: Philips PCF8584 I2C-bus controller product specification, 21 Oct 1997: tables 2 to 5, section 6.4 (own address and the one-bit offset to S0).

Every item has a grade: established, inferred or unknown. A grade says how the item was derived from its source; it does not claim the item was measured on silicon.

## Constants

| Constant | Value | Grade | Source | Description |
|---|---|---|---|---|
| `CLOCK_OSC_12MHZ` | 0x1c | established | IRIX 6.5.7 PROM I2C driver (the value it programs); PCF8584 product specification 21 Oct 1997, table 3 (S24 to S22) | clock-control field: main oscillator 12 MHz |
| `CLOCK_OSC_3MHZ` | 0x0 | inferred | PCF8584 product specification 21 Oct 1997, table 3 (S24 to S22) | clock-control field: main oscillator 3 MHz |
| `CLOCK_OSC_4_43MHZ` | 0x10 | inferred | PCF8584 product specification 21 Oct 1997, table 3 (S24 to S22) | clock-control field: main oscillator 4.43 MHz |
| `CLOCK_OSC_6MHZ` | 0x14 | inferred | PCF8584 product specification 21 Oct 1997, table 3 (S24 to S22) | clock-control field: main oscillator 6 MHz |
| `CLOCK_OSC_8MHZ` | 0x18 | inferred | PCF8584 product specification 21 Oct 1997, table 3 (S24 to S22) | clock-control field: main oscillator 8 MHz |
| `CLOCK_SCL_11KHZ` | 0x2 | inferred | PCF8584 product specification 21 Oct 1997, table 2 (S21, S20) | clock-control SCL select 2: bus speed 11 kHz |
| `CLOCK_SCL_1_5KHZ` | 0x3 | inferred | PCF8584 product specification 21 Oct 1997, table 2 (S21, S20) | clock-control SCL select 3: bus speed 1.5 kHz |
| `CLOCK_SCL_45KHZ` | 0x1 | inferred | PCF8584 product specification 21 Oct 1997, table 2 (S21, S20) | clock-control SCL select 1: bus speed 45 kHz |
| `CLOCK_SCL_90KHZ` | 0x0 | established | IRIX 6.5.7 PROM I2C driver (the value it programs); PCF8584 product specification 21 Oct 1997, table 2 (S21, S20) | clock-control SCL select 0: bus speed 90 kHz |
| `CTRL_ACK` | 0x1 | established | IRIX 6.5.7 PROM I2C driver constants; PCF8584 product specification 21 Oct 1997, table 4 (S1 bit order) | control register bit 0, send acknowledge as a master receiver |
| `CTRL_ENI` | 0x8 | established | IRIX 6.5.7 PROM I2C driver constants; PCF8584 product specification 21 Oct 1997, table 4 (S1 bit order) | control register bit 3, interrupt output enable; the driver defines it and never sets it |
| `CTRL_ES1` | 0x20 | established | IRIX 6.5.7 PROM I2C driver constants; PCF8584 product specification 21 Oct 1997, table 4 (S1 bit order) and section 6.8.1 | control register bit 5, register select 1; with ESO set, ES1 set selects the long-distance (4-wire) mode, in which only S0 and S1 are addressable |
| `CTRL_ES2` | 0x10 | established | IRIX 6.5.7 PROM I2C driver constants; PCF8584 product specification 21 Oct 1997, table 4 (S1 bit order) | control register bit 4, register select 2; the driver never sets it |
| `CTRL_ESO` | 0x40 | established | IRIX 6.5.7 PROM I2C driver constants; PCF8584 product specification 21 Oct 1997, table 4 (S1 bit order) and section 6.8.1 | control register bit 6; serial interface enable; with it clear, ES1 and ES2 choose the own-address, clock-control or interrupt-vector register |
| `CTRL_PIN` | 0x80 | established | IRIX 6.5.7 PROM I2C driver constants; PCF8584 product specification 21 Oct 1997, table 4 (S1 bit order) and section 6.8.1 | control register bit 7, PIN (pending interrupt not, active low); writing one resets the status bits |
| `CTRL_STA` | 0x4 | established | IRIX 6.5.7 PROM I2C driver constants; PCF8584 product specification 21 Oct 1997, table 4 (S1 bit order) | control register bit 2, generate START |
| `CTRL_STO` | 0x2 | established | IRIX 6.5.7 PROM I2C driver constants; PCF8584 product specification 21 Oct 1997, table 4 (S1 bit order) | control register bit 1, generate STOP |
| `OWN_ADDRESS_MASK` | 0x7f | inferred | PCF8584 product specification 21 Oct 1997, section 6.4 (program 0x55, recognised address 0xaa) | own-address register: seven-bit address in the low bits; the chip shifts it left one bit on the wire, as transaction addresses are shifted |
| `STAT_AAS` | 0x4 | established | IRIX 6.5.7 PROM I2C driver constants | status register bit 2, addressed as a slave; a transfer is refused if it is set |
| `STAT_BER` | 0x10 | established | IRIX 6.5.7 PROM I2C driver constants | status register bit 4, bus error; a transfer is refused if it is set |
| `STAT_BNB` | 0x1 | established | IRIX 6.5.7 PROM I2C driver constants | status register bit 0, bus not busy (one is idle) |
| `STAT_LAB` | 0x2 | established | IRIX 6.5.7 PROM I2C driver constants | status register bit 1, arbitration lost; a transfer is refused if it is set |
| `STAT_LRB` | 0x8 | established | IRIX 6.5.7 PROM I2C driver constants | status register bit 3, last received bit (a NAK reads one) while AAS is clear; also AD0, the general-call flag, while AAS is set |
| `STAT_STS` | 0x20 | established | IRIX 6.5.7 module controller firmware source, I2C status constants; PCF8584 product specification 21 Oct 1997, table 4 (S1 bit order) | status register bit 5, stop detected in slave receiver mode; the Hub driver does not test it |
