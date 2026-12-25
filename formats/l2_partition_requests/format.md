<!-- generated from formats/l2_partition_requests/format.toml by defs-gen - do not edit, change the source -->
<!-- SPDX-License-Identifier: BSD-3-Clause -->
<!-- defs-gen 5 -->
<!-- input sha256 2c3cebd99e2301e7ea1e89245fa96a003e52f6f6254b5544d5c35983e66285ee -->

# request codes of the L2 partition task image

Request codes of the L2 controller partition task image. Codes are unique within the image.

Unit `l2_partition_requests`, macro prefix `L2P`.
Default source: L2 1.44.0 partition task image (l2part).

Every item has a grade: established, inferred or unknown. A grade says how the item was derived from its source; it does not claim the item was measured on silicon.

## Words

| Word | Width | Grade | Source |
|---|---|---|---|
| `CMD` | 32 | established | L2 1.44.0 partition task image (l2part) |

### Word `CMD`

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 15:0 | `code` | established | partition_for_brick=1, partition_environment=2, database_get=3, database_time=4, database_set=5, mode_set=6, park_request=7, release_parked=8 | L2 1.44.0 partition task image (l2part) |  |
