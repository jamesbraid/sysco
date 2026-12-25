<!-- generated from formats/l1_link_framing/format.toml by defs-gen - do not edit, change the source -->
<!-- SPDX-License-Identifier: BSD-3-Clause -->
<!-- defs-gen 5 -->
<!-- input sha256 8b0103c5a64b9a8b795c5f658d886fefa0545a0eedb8fc1a054643b74cc774a5 -->

# frame bytes and link context constants of the ColdFire L1 node and peer links

Constants of the PPP-style frame that the ColdFire L1 uses on its node link (the Bedrock UART) and on
its RS-422 peer links. The frame bytes and the receive check value are shared by both links. The
context values (body offset, growth limit, escape list) belong to the peer link and the node port's
setup.

Grades: the byte values and context numbers are read from the L1 image's frame and link set-up code.
The meaning given to each one is an inference unless the item says otherwise.

Unit `l1_link_framing`, macro prefix `L1LF`.
Default source: IRIX 6.5.30 l1.bin (L1 1.44.0, Origin 300 range) frame sender, peer-link set-up and node-port set-up.

Every item has a grade: established, inferred or unknown. A grade says how the item was derived from its source; it does not claim the item was measured on silicon.

## Constants

| Constant | Value | Grade | Source | Description |
|---|---|---|---|---|
| `FRAME_CHECK_RECEIVE` | 0xf0b8 | established | L1 1.44.0 package 1, receive check at 0xffe6276c | check value a receiver tests for a good frame |
| `FRAME_CHECK_SEED` | 0xffff | established | L1 1.44.0 package 1, frame sender 0xffe623b4 (0xffe623ee), sent complemented and low byte first (0xffe624aa to 0xffe624ca) | start value of the 16-bit frame check; sent low byte first, complemented |
| `FRAME_ESCAPE` | 0x7d | established | L1 1.44.0 package 1, frame sender 0xffe623b4 (0xffe623e4, 0xffe62436, 0xffe62444) | escape byte; the byte it stands for is exclusive-or'd with FRAME_ESCAPE_XOR |
| `FRAME_ESCAPE_XOR` | 0x20 | established | L1 1.44.0 package 1, frame sender 0xffe623b4 (0xffe623e4, 0xffe62436, 0xffe62444) | value XOR'd into an escaped byte |
| `FRAME_FLAG` | 0x7e | established | L1 1.44.0 package 1, frame sender 0xffe623b4 (0xffe623e4, 0xffe62436, 0xffe62444) | frame delimiter on both links |
| `NODE_BODY_CAP` | 0x100 | inferred | L1 1.44.0 package 1, node-port context set-up 0xffe346ce to 0xffe34706 (0x100 as both buffer sizes) | receive body cap of the node port, in bytes, with no growth |
| `PEER_BODY_OFFSET` | 0x10 | established | L1 1.44.0 package 1, peer-link context set-up 0xffe2e082 to 0xffe2e086 (0x10 pushed) | receive body offset in bytes; read as the segment's reserved header, which is inferred |
| `PEER_ESCAPE_TX_A` | 0x11 | inferred | L1 1.44.0 package 1, sender escape test 0xffe623fa to 0xffe62420 with the peer context set at 0xffe2e07a to 0xffe2e0b0 (escape flag argument 1, 0x0d flag argument 0; context set-up 0xffe62330) | on the peer link the context escapes this byte on transmit (constants established, meaning inferred) |
| `PEER_ESCAPE_TX_B` | 0x13 | inferred | L1 1.44.0 package 1, sender escape test 0xffe623fa to 0xffe62420 with the peer context set at 0xffe2e07a to 0xffe2e0b0 (escape flag argument 1, 0x0d flag argument 0; context set-up 0xffe62330) | on the peer link the context escapes this byte on transmit (constants established, meaning inferred) |
| `PEER_GROWTH_LIMIT` | 0x410 | established | L1 1.44.0 package 1, peer-link context set-up 0xffe2e082 (0x410 pushed) | receive growth limit in bytes (1,040); with the 16-byte offset a frame carries up to 1,024 data bytes |
