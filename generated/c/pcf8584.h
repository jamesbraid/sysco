/* generated from devices/pcf8584/registers.toml by defs-gen - do not edit,
 * change the source */
/* SPDX-License-Identifier: BSD-3-Clause */
/* defs-gen 5 */
/* input sha256 7accdd286d87789aeba54550c84a2a37c3daf898f0e79e87f069161a3bfe1c69 */
/* control bits and clock-control fields of the PCF8584 I2C-bus controller */
#ifndef PCF8584_GEN_H
#define PCF8584_GEN_H

#include <stdint.h>


#define PCF8584_CLOCK_OSC_12MHZ                      0x1cu /* established */
#define PCF8584_CLOCK_OSC_3MHZ                       0x0u /* inferred */
#define PCF8584_CLOCK_OSC_4_43MHZ                    0x10u /* inferred */
#define PCF8584_CLOCK_OSC_6MHZ                       0x14u /* inferred */
#define PCF8584_CLOCK_OSC_8MHZ                       0x18u /* inferred */
#define PCF8584_CLOCK_SCL_11KHZ                      0x2u /* inferred */
#define PCF8584_CLOCK_SCL_1_5KHZ                     0x3u /* inferred */
#define PCF8584_CLOCK_SCL_45KHZ                      0x1u /* inferred */
#define PCF8584_CLOCK_SCL_90KHZ                      0x0u /* established */
#define PCF8584_CTRL_ACK                             0x1u /* established */
#define PCF8584_CTRL_ENI                             0x8u /* established */
#define PCF8584_CTRL_ES1                             0x20u /* established */
#define PCF8584_CTRL_ES2                             0x10u /* established */
#define PCF8584_CTRL_ESO                             0x40u /* established */
#define PCF8584_CTRL_PIN                             0x80u /* established */
#define PCF8584_CTRL_STA                             0x4u /* established */
#define PCF8584_CTRL_STO                             0x2u /* established */
#define PCF8584_OWN_ADDRESS_MASK                     0x7fu /* inferred */
#define PCF8584_STAT_AAS                             0x4u /* established */
#define PCF8584_STAT_BER                             0x10u /* established */
#define PCF8584_STAT_BNB                             0x1u /* established */
#define PCF8584_STAT_LAB                             0x2u /* established */
#define PCF8584_STAT_LRB                             0x8u /* established */
#define PCF8584_STAT_STS                             0x20u /* established */

#endif /* PCF8584_GEN_H */
