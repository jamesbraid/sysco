// @generated from devices/pcf8584/registers.toml by defs-gen - do not edit, change the source
// SPDX-License-Identifier: BSD-3-Clause
// defs-gen 5
// input sha256 7accdd286d87789aeba54550c84a2a37c3daf898f0e79e87f069161a3bfe1c69
// control bits and clock-control fields of the PCF8584 I2C-bus controller
#![allow(dead_code)]
#![allow(clippy::doc_markdown)]
#![cfg_attr(rustfmt, rustfmt_skip)]

pub const CLOCK_OSC_12MHZ: u32 = 0x1c; // established
pub const CLOCK_OSC_3MHZ: u32 = 0x0; // inferred
pub const CLOCK_OSC_4_43MHZ: u32 = 0x10; // inferred
pub const CLOCK_OSC_6MHZ: u32 = 0x14; // inferred
pub const CLOCK_OSC_8MHZ: u32 = 0x18; // inferred
pub const CLOCK_SCL_11KHZ: u32 = 0x2; // inferred
pub const CLOCK_SCL_1_5KHZ: u32 = 0x3; // inferred
pub const CLOCK_SCL_45KHZ: u32 = 0x1; // inferred
pub const CLOCK_SCL_90KHZ: u32 = 0x0; // established
pub const CTRL_ACK: u32 = 0x1; // established
pub const CTRL_ENI: u32 = 0x8; // established
pub const CTRL_ES1: u32 = 0x20; // established
pub const CTRL_ES2: u32 = 0x10; // established
pub const CTRL_ESO: u32 = 0x40; // established
pub const CTRL_PIN: u32 = 0x80; // established
pub const CTRL_STA: u32 = 0x4; // established
pub const CTRL_STO: u32 = 0x2; // established
pub const OWN_ADDRESS_MASK: u32 = 0x7f; // inferred
pub const STAT_AAS: u32 = 0x4; // established
pub const STAT_BER: u32 = 0x10; // established
pub const STAT_BNB: u32 = 0x1; // established
pub const STAT_LAB: u32 = 0x2; // established
pub const STAT_LRB: u32 = 0x8; // established
pub const STAT_STS: u32 = 0x20; // established
