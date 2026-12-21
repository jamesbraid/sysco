# MMSC LCD splash image and MetaFONT assets

The Origin 2000 Multi-Module System Controller (MMSC) firmware image (`mmscfw.bin`,
little-endian i486 OMAGIC a.out, version 2.3 as shipped with IRIX 6.5.30) embeds a
640x400 planar splash graphic, its 8-color palette, and two fixed-cell `METAFONT`
bitmap fonts in the `data` segment.

All addresses below are load addresses from the IRIX 6.5.30 `mmscfw.bin` nlist
table (`text` at `0x108000`, `data` at `0x1afbd8`, `bss` at `0x1d87d8`). Extraction
is implemented by `tools/sysco/mmsc_assets.py` in the shared toolset repository,
which locates the splash by symbol and fonts by symbol plus validated `data`-segment
header scan.

## Splash image (`_backimg`) and palette (`_imgPal`)

- **Palette `_imgPal`** (`0x1b39b8`, 48 bytes, **established**): eight entries of
  three big-endian 16-bit words (`R`, `G`, `B`), each holding an 8-bit channel value
  in the low byte (`0x0000` to `0x00ff`).

| Index | Raw RGB (`>3H`) | Hex | Appearance |
|---:|---|---|---|
| 0 | `(28, 29, 33)` | `#1c1d21` | dark charcoal |
| 1 | `(152, 154, 158)` | `#989a9e` | mid grey |
| 2 | `(27, 69, 124)` | `#1b457c` | dark blue |
| 3 | `(218, 218, 218)` | `#dadada` | light grey |
| 4 | `(92, 100, 113)` | `#5c6471` | steel grey |
| 5 | `(177, 178, 180)` | `#b1b2b4` | silver |
| 6 | `(33, 51, 77)` | `#21334d` | navy blue |
| 7 | `(251, 253, 251)` | `#fbfdfb` | near white (background) |

- **Image `_backimg`** (`0x1b39e8`, 122,776 bytes before `GRAFIX_DATA` at
  `0x1d2df8`, **established**): a 12-byte little-endian header (`<6H`) followed by
  uncompressed plane-major 1-bpp pixel planes, MSB-first within each byte.

| Offset | Field | Value |
|---|---|---:|
| `0x00` | width (pixels) | 640 |
| `0x02` | height (pixels) | 400 |
| `0x04` | align | 0 |
| `0x06` | row stride (bytes per plane row) | 80 |
| `0x08` | bits per plane pixel | 1 |
| `0x0a` | plane count | 4 |

- **Plane layout and truncation** (**established**): each plane is
  `80 * 400 = 32,000` bytes (128,000 bytes for four planes). In the 6.5.30 image,
  the symbol span stops 5,236 bytes short of 128,012 bytes; the missing tail lies in
  plane 3, and all 26,764 present bytes of plane 3 are `0xff`.
- **Pixel index masking** (**established** for decoded image; **inferred** for the
  runtime palette slot): with plane 3 set to 1 across the entire image, raw pixel
  indices occupy 8..15. Masking with `& 7` indexes `_imgPal` directly and produces a
  clean metallic cube mark beside the blue `SiliconGraphics` wordmark with a grey
  drop shadow on the near-white `#fbfdfb` background. Placing `_imgPal` in the
  upper half (indices 8..15) leaves indices 0..7 free for other display colors.

## Embedded `METAFONT` tables

Two `METAFONT` bitmap font records appear in the `data` segment of the 6.5.30 image.
`_sys_96_10x24` carries an nlist symbol; `sys08 8x8` does not and is located by
scanning `data` for the validated header.

| Font name | Symbol | Load address | Cell | Ascent / descent | Line height | Encoding range | Glyph count | Record size |
|---|---|---|---|---|---:|---|---:|---:|
| `SYS 96 10x24` | `_sys_96_10x24` | `0x1b23e0` | 10x24 | 19 / 5 | 26 | `0x20..0x7f` | 96 | 5,118 bytes |
| `sys08 8x8` | *(none)* | `0x1d5510` | 8x8 | 7 / 1 | 9 | `0x20..0x7f` | 96 | 2,262 bytes |

Note: the linker symbol size for `_sys_96_10x24` is 5,072 bytes, while the header's
`0x32`-byte prefix plus `font_size` (`0x13cc` = 5,068) spans 5,118 bytes.

### Record layout

All multi-byte fields are little-endian (**established** against both 6.5.30 records):

| Offset | Relative to | Field | Notes |
|---|---|---|---|
| `0x00` | record | signature | `0x22 0x01` |
| `0x02` | record | Pascal name | 1-byte length followed by ASCII name |
| `0x32` | record | magic | ASCII `METAFONT` (8 bytes) |
| `0x08` | `METAFONT` | `hdr_len` (`u16`) | `0x0050` (80) |
| `0x0a` | `METAFONT` | `font_size` (`u32`) | `0x13cc` (10x24), `0x08a4` (8x8) |
| `0x22` | `METAFONT` | `min_char`, `max_char` (`u8`, `u8`) | `0x20`, `0x7f` in both fonts |
| `0x24` | `METAFONT` | `max_width`, `height` (`u16`, `u16`) | `10, 24` and `8, 8` |
| `0x2a` | `METAFONT` | `ascent`, `descent`, `line_height` (`3 * u16`) | `ascent + descent == height` |
| `0x3c` | `METAFONT` | `off_loc` (`u32`) | relative to `METAFONT` |
| `0x40` | `METAFONT` | `off_wid` (`u32`) | relative to `METAFONT` |
| `0x54` | `METAFONT` | `off_bmp` (`u32`) | relative to **record start** (`0x4e4`, `0x4a4`) |

Before the offset and width tables sits a 16-byte bitmap descriptor carrying
`row_bytes`, `pix_width`, and `pix_height` (`3 * u16`, with the marker
`01 00 01 00 bc 03` at descriptor offset `+10`). Both fonts satisfy
`row_bytes * pix_height == font_size - off_bmp`:

- `SYS 96 10x24`: `159 * 24 = 3,816 == 0x13cc - 0x04e4` (`pix_width = 1272`).
- `sys08 8x8`: `128 * 8 = 1,024 == 0x08a4 - 0x04a4` (`pix_width = 1024`).

### Strip indexing

Each bitmap is a single row-major 1-bpp strip (`pix_height` rows of `row_bytes`
bytes, MSB-first). For both fonts, the width table ends with a `0xffff` marker
immediately before `record + off_bmp`. Character code `c` starts at bit column
`(c - 1) * max_width` in each row, so space (`0x20`) sits at bit 310 in
`SYS 96 10x24` and bit 248 in `sys08 8x8`, and `0x7f` renders the framed X box
in both fonts.

## L1 and L2 display note

The Origin 2000 MMSC splash and `METAFONT` graphics above are specific to the i486
MMSC firmware. The later Origin 300/350/3000 L1 controllers drive a 12-character
module display over a two-wire interface rather than a pixel framebuffer; see
[cbrick-env-pimm-display-usb.md](../l1/cbrick-env-pimm-display-usb.md).
The L2 rack controller drives a 320x240 LCD through an Epson SED1375-family
controller exposed at `/dev/fb0`; see
[board-contract.md](../../../platforms/l2/board-contract.md) and
[kernel-interface.md](../l2/kernel-interface.md).
