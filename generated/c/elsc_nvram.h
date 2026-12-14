/* generated from devices/elsc_nvram/registers.toml by defs-gen - do not edit,
 * change the source */
/* SPDX-License-Identifier: BSD-3-Clause */
/* defs-gen 5 */
/* input sha256 47ecef199bfee846cd5722a7ac32214930bd27a1e6a8bc7c7d613aa696f9b0c3 */
/* configuration block of the module controller's non-volatile store */
#ifndef ELSCNV_GEN_H
#define ELSCNV_GEN_H

#include <stdint.h>


#define ELSCNV_CFG_CELL                              0x70du /* inferred */
#define ELSCNV_CFG_CLUSTER                           0x70cu /* inferred */
#define ELSCNV_CFG_CONTROLLER                        0x707u /* established */
#define ELSCNV_CFG_CONTROLLER_AUTO_POWER             0x2u /* established */
#define ELSCNV_CFG_CONTROLLER_FANS_HIGH              0x1u /* established */
#define ELSCNV_CFG_DOMAIN                            0x70bu /* inferred */
#define ELSCNV_CFG_MARKER_VALUE                      0x37u /* established */
#define ELSCNV_CFG_PARTITION                         0x70au /* inferred */
#define ELSCNV_CFG_PASSWORD                          0x701u /* established */
#define ELSCNV_CFG_PASSWORD_LEN                      0x4u /* established */
#define ELSCNV_CFG_RESERVED_FIRST                    0x70eu /* inferred */
#define ELSCNV_CFG_SELFTEST                          0x709u /* inferred */
#define ELSCNV_CFG_SWITCH_PHYSICAL_XOR               0x706u /* established */
#define ELSCNV_CFG_SWITCH_VIRTUAL_XOR                0x705u /* established */

#endif /* ELSCNV_GEN_H */
