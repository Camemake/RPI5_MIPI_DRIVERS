# ov7251 registers

Register notes for the OV7251 mode that streamed on a Raspberry Pi 5, CAM/DISP 0. The driver is the kernel `ov7251` module. OMNIVISION describes the sensor at [OV7251](https://www.ovt.com/products/ov7251/). The module is the [OV7251 VGA FF for Raspberry Pi](https://www.camemake.eu/shop/cm-mipi-ov7251-rpi-ov7251-vga-ff-for-raspberry-pi-1083).

Access is I2C address `0x60`. The register address is 16 bits. The value is 8 bits.

## Picture

| Field | Value | Register |
| --- | --- | --- |
| Output | 640×480 | `0x3808` = `0x02`, `0x3809` = `0x80`, `0x380a` = `0x01`, `0x380b` = `0xe0` |
| Array | 656×496 native, 648×488 active | The output window starts at column 4, row 4 |
| Data format | mono RAW10 | `0x3662` = `0x01` in the 1-lane mode table |
| Packed stride | 800 bytes | 640 × 10 / 8. `sizeimage` 384000. Fourcc `Y10P` |
| Lanes | 1 | Endpoint `data-lanes` is `<1>`. The clock lane is non-continuous |
| Line length | 928 | `0x380c` = `0x03`, `0x380d` = `0xa0` |
| Frame length, 30 fps | 1724 lines | `0x380e` = `0x06`, `0x380f` = `0xbc` |
| Horizontal blank the driver reports | 288 | 928 − 640 |
| Vertical blank the driver reports | 1244 | 1724 − 480 |
| Exposure at stream start | 504 lines | `0x3500`, `0x3501`, `0x3502` |
| Analog gain at stream start | code 16 | `0x350a`, `0x350b`. The control runs from 16 to 1023 |
| Link frequency | 240 MHz | Receiver log `Using a link rate of 480 Mbps` |
| Pixel rate the driver reports | 48 MHz | 240 MHz × 2 × 1 lane / 10 bits |
| Clock | 24 MHz | The crystal is on the module. GPIO 35 is not driven |

The kernel driver also has a 60 frame-per-second table, frame length 860 (`0x380e` = `0x03`, `0x380f` = `0x5c`), and a 90 frame-per-second table, frame length 572 (`0x380e` = `0x02`, `0x380f` = `0x3c`). Line length stays 928. The mode that came up on this board is the 30 frame-per-second table. A 3 second capture held 88 frames.

## Chip id and revision

`0x300a` reads `0x77`. `0x300b` reads `0x50`. Together that is `0x7750`. The driver rejects any other pair.

`0x3029` bits 7:4 are the revision. This module reads `0x7`. The driver prints that as revision 1F: `OV7251 revision 7 (1F) detected at address 0x60`.

## `0x0100` stream

`0` is standby. `1` starts streaming. The driver writes `1` after the mode table, the PLL, the exposure, the gain, and the trigger setting.

## Exposure

`0x3500`, `0x3501`, and `0x3502` hold the exposure. The driver's control is in whole lines. It stores the top 4 bits of the line count in `0x3500`, the next 8 bits in `0x3501`, and the low 4 bits in the high nibble of `0x3502`.

The 30 frame-per-second mode starts at 504 lines. The longest exposure that mode allows is 1704 lines, which is the frame length minus 20. The 60 frame-per-second maximum is 840 lines. The 90 frame-per-second maximum is 552 lines.

## Analog gain

`0x350a` holds bits 9:8. `0x350b` holds bits 7:0. The driver writes code 16 when the stream starts. The control accepts 16 through 1023.

## Window

| Register | 30 fps value | Meaning |
| --- | --- | --- |
| `0x3800`, `0x3801` | `0x0004` | Horizontal start |
| `0x3802`, `0x3803` | `0x0004` | Vertical start |
| `0x3804`, `0x3805` | `0x028b` | Horizontal end |
| `0x3806`, `0x3807` | `0x01eb` | Vertical end |
| `0x3808`, `0x3809` | `0x0280` | Output width, 640 |
| `0x380a`, `0x380b` | `0x01e0` | Output height, 480 |
| `0x3810`, `0x3811` | `0x0004` | Horizontal offset |
| `0x3812`, `0x3813` | `0x0005` | Vertical offset |
| `0x3814`, `0x3815` | `0x11` | Horizontal and vertical subsample, 1× |

## Mirror

`0x3820` bit 2 is vertical flip. `0x3821` bit 2 is horizontal mirror. The 30 frame-per-second table writes `0x3820` = `0x40` and `0x3821` = `0x00`, so both of those bits are clear. The driver can set either bit from the V4L2 flip controls.

## Test pattern

`0x5e00` bit 7 turns the test pattern on.

## PLL for 24 MHz and a 240 MHz link

The driver writes these after it has checked that the clock is 24 MHz and the link is 240 MHz.

| Register | Value | Role |
| --- | --- | --- |
| `0x30b4` | `0x03` | PLL1 pre-divider |
| `0x30b3` | `0x64` | PLL1 multiplier |
| `0x30b1` | `0x01` | PLL1 divider |
| `0x30b0` | `0x0a` | PLL1 pixel divider |
| `0x30b5` | `0x05` | PLL1 MIPI divider |
| `0x3098` | `0x04` | PLL2 pre-divider |
| `0x3099` | `0x28` | PLL2 multiplier |
| `0x309d` | `0x00` | PLL2 divider |
| `0x309a` | `0x05` | PLL2 system divider |
| `0x309b` | `0x04` | PLL2 ADC divider |

The same driver also accepts a 19.2 MHz clock and a 319.2 MHz link. This module was run at 24 MHz and 240 MHz. The receiver logged 480 Mbps.

## Trigger

The streamed capture left the sensor free-running. That is `trigger_mode` 0, the driver's default.

| `0x3666` | `0x3c03` | Mode |
| --- | --- | --- |
| `0x0a` | `0x00` | Free running. The driver writes this pair unless the module parameter `trigger_mode` is 2 |
| `0x00` | `0x17` | External trigger, sink. `trigger_mode=2` writes this pair |

`trigger_mode` 1 is named as a trigger source and is not implemented in this driver.
