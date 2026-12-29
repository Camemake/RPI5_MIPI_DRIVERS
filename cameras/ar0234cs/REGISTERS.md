# ar0234cs registers

This file is everything this driver names or writes. A row with no note is a mode-table value. The driver does not document a bit field for that address.

## What the driver records

Color onsemi AR0234CS CSI-2 sensor driver for Raspberry Pi 5.
1920x1200 GRBG RAW10, 2 lanes. Registers are 16-bit address and
16-bit value. Chip id 0x0a56 at 0x3000 is the color part. 0x1a56
is the mono part and is rejected here.
The 10-bit PLL list is the one published for a 24 MHz clock:
pre-divider 8, multiplier 150, VCO 450 MHz. This module's crystal
is 27 MHz, so the same ratios run at 450 * 27/24 = 506.25 MHz.
The MIPI timing bytes stay with that table. 0x31ae=0x0202 is 2 lanes.
Stream on is 0x301a=0x205c. Standby is 0x301a=0x2058.

## Named registers

| Name | Address |
| --- | --- |
| `AR0234CS_REG_CHIP_ID` | `0x3000` |
| `AR0234CS_FRAME_LENGTH` | `0x300a` |
| `AR0234CS_LINE_LENGTH` | `0x300c` |
| `AR0234CS_REG_EXPOSURE` | `0x3012` |
| `AR0234CS_REG_RESET` | `0x301a` |
| `AR0234CS_REG_ANALOG_GAIN` | `0x3060` |

## Frame timing and controls

| Field | Value | Where it comes from |
| --- | --- | --- |
| Output width | 1920 | Mode window `0x3004=0x0008` to `0x3008=0x0787` |
| Output height | 1200 | Mode window `0x3002=0x0008` to `0x3006=0x04b7` |
| Packed stride | 2400 bytes | 1920 pixels × 10 bits / 8. Fourcc `pgAA` |
| Frame length | `0x04c4` (1220) | `0x300a` |
| Line length register | `0x0264` (612) | `0x300c`. This is not the pixel line length |
| Horizontal blank | 1194 | Pixel rate 202500000 and about 53 to 60 frames a second give a line length of 3114. `hblank` is 3114 − 1920 |
| Vertical blank | 20 | 1220 − 1200 |
| Exposure in the table | 732 lines | `0x3012=0x02dc` |
| Exposure the driver applies | 732 lines | Default of the `exposure` control. Range 1 to 1140 |
| Analogue gain in the table | `0x3060=0x000e` | Coarse 0, fine 14. Gain 1.875× |
| Analogue gain the driver applies | `0x0e` | Default of the `analogue_gain` control. Range `0x00` to `0x40` |
| Digital gain | `0x305e=0x0080` | 1× |

Gain is `(1 << coarse) * (1 + fine/16)`, with coarse in `0x3060[6:4]` and fine in `0x3060[3:0]`. Code `0x40` is 16×.

Stream start writes soft reset `0x301a=0x0001`, waits 200 ms, writes standby `0x301a=0x2058`, writes the mode list, writes the stored exposure and gain, waits 50 ms, then writes stream on `0x301a=0x205c`.

## `ar0234cs_1920x1200`

51 entries, in the order the driver writes them.

- `0x302a` = `0x5`
- `0x302c` = `0x1`
- `0x302e` = `0x8`
- `0x3030` = `0x96`
- `0x3036` = `0xa`
- `0x3038` = `0x1`
- `0x31b0` = `0x82`
- `0x31b2` = `0x5c`
- `0x31b4` = `0x4248`
- `0x31b6` = `0x4258`
- `0x31b8` = `0x904b`
- `0x31ba` = `0x30b`
- `0x31bc` = `0xd89`
- `0x3354` = `0x2b`
- `0x31ac` = `0xa0a`
- `0x31ae` = `0x202`
- `0x30b0` = `0x28`
- `0x306e` = `0x9010`
- `0x3082` = `0x3`
- `0x31d0` = `0x0`
- `0x3088` = `0x8050`
- `0x3086` = `0x9237`
- `0x3096` = `0x280`
- `0x31e0` = `0x3`
- `0x3f4c` = `0x121f`
- `0x3f4e` = `0x121f`
- `0x3f50` = `0xb81`
- `0x3ed2` = `0xfa96`
- `0x3180` = `0x824f`
- `0x3ecc` = `0xc42`
- `0x3ecc` = `0xc42`
- `0x30f0` = `0x2283`
- `0x3102` = `0x5000`
- `0x30b4` = `0x11`
- `0x3064` = `0x1982`
- `0x3088` = `0x81ba`
- `0x3086` = `0x3d02`
- `0x30ba` = `0x7626`
- `0x3002` = `0x8`
- `0x3004` = `0x8`
- `0x3006` = `0x4b7`
- `0x3008` = `0x787`
- `0x30a2` = `0x1`
- `0x30a6` = `0x1`
- `0x3040` = `0x0`
- `0x300a` = `0x4c4`
- `0x300c` = `0x264`
- `0x3012` = `0x2dc`
- `0x305e` = `0x80`
- `0x3060` = `0xe`
- `0x3070` = `0x0`
