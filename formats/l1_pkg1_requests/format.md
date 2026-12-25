<!-- generated from formats/l1_pkg1_requests/format.toml by defs-gen - do not edit, change the source -->
<!-- SPDX-License-Identifier: BSD-3-Clause -->
<!-- defs-gen 5 -->
<!-- input sha256 8fe9033fdfd95cfd7f663aba399465a110b64b1940854c62cdf673edf4f366aa -->

# console request codes of ColdFire L1 package 1

Console request codes of one ColdFire L1 firmware package. Codes are unique within the package.

Unit `l1_pkg1_requests`, macro prefix `L1P1`.
Default source: IRIX 6.5.30 l1.bin (L1 1.44.0), ColdFire package 1 image.

Every item has a grade: established, inferred or unknown. A grade says how the item was derived from its source; it does not claim the item was measured on silicon.

## Words

| Word | Width | Grade | Source |
|---|---|---|---|
| `CMD` | 32 | established | IRIX 6.5.30 l1.bin (L1 1.44.0), ColdFire package 1 image |

### Word `CMD`

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 15:0 | `code` | established | command_task_loop=0, general_req_read_debug_switches=1, general_req_rack_bay=2, general_req_rack_bay_type=3, general_req_brick_serial=4, general_req_firmware_revision=5, general_req_eeprom_read=6, general_req_eeprom_format=7, general_req_system_serial=8, general_req_partition_get=9, general_req_port_speeds=10, general_req_two_bit_setting=11, general_req_attached_ports_1_to_4=12, general_req_attached_ports_5_and_10=13, general_req_requesting_port=14, general_req_last_event_reasons=15, general_req_processor_masks=16, general_req_scan_record=17, flash_req_status=114, flash_req_0x73=115, flash_req_0x74=116, power_bay_flash_req_0x92=146, power_bay_flash_req_0x93=147, power_bay_flash_req_0x94=148, general_req_write_debug_switches=4097, general_req_console_subchannel=4098, general_req_console_volunteer=4099, general_req_display_line_1=4100, general_req_display_line_2=4101, general_req_partition_set=4102, general_req_event_subchannel_set=4103, general_req_two_bit_setting_set=4104, general_req_panel_control=4105, general_req_event_subchannel_clear=4106, general_req_prom_version_report=4107, general_req_per_processor_setting=4108, general_req_system_reset=8193, general_req_pci_operation_a=8194, general_req_pci_operation_b=8195, general_req_pci_operation_c=8196, general_req_power_down=8197, general_req_lifecycle_third_action=8198, general_req_expander_read=8199, general_req_expander_write=8200, general_req_inventory=16384, general_req_controller_reboot=16386 | IRIX 6.5.30 l1.bin (L1 1.44.0), ColdFire package 1 image |  |
