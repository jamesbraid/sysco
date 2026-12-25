<!-- generated from formats/l2_router_requests/format.toml by defs-gen - do not edit, change the source -->
<!-- SPDX-License-Identifier: BSD-3-Clause -->
<!-- defs-gen 5 -->
<!-- input sha256 877400033358bc5733bdc0424e204b91d1981956aabae6bedaaa0326b17f4e08 -->

# request codes of the L2 router library

Request codes of the L2 controller router library. Codes are unique within the library.

Unit `l2_router_requests`, macro prefix `L2R`.
Default source: L2 1.44.0 router library.

Every item has a grade: established, inferred or unknown. A grade says how the item was derived from its source; it does not claim the item was measured on silicon.

## Words

| Word | Width | Grade | Source |
|---|---|---|---|
| `CMD` | 32 | established | L2 1.44.0 router library |

### Word `CMD`

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 15:0 | `code` | established | chunk_first_flagged=12289, chunk_first=12290, chunk_next=12291 | L2 1.44.0 router library |  |
