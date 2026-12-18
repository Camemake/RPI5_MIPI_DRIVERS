# ov9281 registers

Register notes for the OV9281 mode that streamed on a Raspberry Pi 5, CAM/DISP 0. The driver is `ov9281.c` in this folder. OMNIVISION describes the sensor at [OV9281](https://www.ovt.com/products/ov9281/). The module is the [OV9281 1MP FF for Raspberry Pi](https://www.camemake.eu/shop/cm-mipi-ov9281-rpi-ov9281-1mp-ff-for-raspberry-pi-1107).

Access is I2C address `0x60`. The register address is 16 bits. The value is 8 bits.

## Picture

| Field | Value | Register |
| --- | --- | --- |
| Output | 1280×800 | `0x3808` = `0x05`, `0x3809` = `0x00`, `0x380a` = `0x03`, `0x380b` = `0x20` |
| Data format | mono RAW10 | `0x3662` = `0x05` |
| Packed stride | 1600 bytes | 1280 × 10 / 8. `sizeimage` 1280000. Fourcc `Y10P` |
| Lanes | 2 | Endpoint `data-lanes` is `<1 2>` |
| Line length in the table | 728 | `0x380c` = `0x02`, `0x380d` = `0xd8` |
| Frame length | 910 lines | `0x380e` = `0x03`, `0x380f` = `0x8e` |
| Horizontal blank the driver reports | 1632 | The control uses total `0x0b60` (2912) minus 1280. The table's line length is 728 |
| Vertical blank the driver reports | 110 | 910 − 800 |
| Exposure in the table | 681 lines | `0x3500` = `0x00`, `0x3501` = `0x2a`, `0x3502` = `0x90` |
| Gain code in the table | `0x10` | `0x3508` = `0x00`, `0x3509` = `0x10` |
| Link frequency | 450 MHz | Receiver log `Using a link rate of 900 Mbps` |
| Pixel rate the driver reports | 180 MHz | 450 MHz × 2 × 2 lanes / 10 bits |
| Clock | 27 MHz | The crystal is on the module. GPIO 35 is not driven |

The list was written for a 24 MHz clock, 120 frames per second, and 800 Mbps per lane, so that list's link is 400 MHz. This module's crystal is 27 MHz, and the same PLL bytes run at 450 MHz (`400 × 27 / 24`). A 3 second capture held 354 frames. The browser preview is the full gray picture, about 20 frames a second.

## Chip id

`0x300a` reads `0x92`. `0x300b` reads `0x81`. Together that is `0x9281`. The driver rejects any other pair. Probe prints `OV9281 id 0x9281, 2 lanes, link 450000000 Hz, xclk 27000000`.

## `0x0100` stream

`0` is standby. `1` starts streaming. Before the table the driver writes standby, then soft reset `0x0103` = `0x01`, then waits 10 ms. After the table it waits another 10 ms and writes `0x0100` = `0x01`. The table itself leaves the sensor stopped.

## Exposure

`0x3500`, `0x3501`, and `0x3502` hold the exposure. The table writes `0x00`, `0x2a`, and `0x90`. As one 24-bit value that is `0x002a90`. The line count is that value shifted right by 4, which is `0x2a9`, 681 lines.

## Gain

`0x3508` is `0x00`. `0x3509` is `0x10`.

## Window

| Register | Value | Meaning |
| --- | --- | --- |
| `0x3800`, `0x3801` | `0x0000` | Horizontal start |
| `0x3802`, `0x3803` | `0x0000` | Vertical start |
| `0x3804`, `0x3805` | `0x050f` | Horizontal end, 1295 |
| `0x3806`, `0x3807` | `0x032f` | Vertical end, 815 |
| `0x3808`, `0x3809` | `0x0500` | Output width, 1280 |
| `0x380a`, `0x380b` | `0x0320` | Output height, 800 |
| `0x3810`, `0x3811` | `0x0008` | Horizontal offset, 8 |
| `0x3812`, `0x3813` | `0x0008` | Vertical offset, 8 |
| `0x3814`, `0x3815` | `0x11` | Horizontal and vertical subsample, 1× |

## Mirror

`0x3820` bit 2 is vertical flip. `0x3821` bit 2 is horizontal mirror. The table writes `0x3820` = `0x40` and `0x3821` = `0x00`, so both of those bits are clear.

## PLL bytes for the 24 MHz list

| Register | Value |
| --- | --- |
| `0x0302` | `0x32` |
| `0x030d` | `0x50` |
| `0x030e` | `0x02` |

`0x3662` = `0x05` selects RAW10. `0x4800` = `0x00`. `0x5e00` = `0x00`.

## Power and clock

The overlay connects `avdd` to `cam0_reg`, and `dovdd` and `dvdd` to `cam_dummy_reg`. `cam0_reg` is GPIO 34. The driver holds that pin high while the sensor is on. The reset GPIO is optional and this overlay does not define one. `cam0_clk` is 27000000. The crystal is on the module. GPIO 35 stays unmuxed.

The Pi kernel's `ov9282` driver matches `ovti,ov9281` and rejects any clock other than 24 MHz. `install.sh` keeps that module from loading.

## Write order

94 rows, in the order the driver writes them. `0x0103` = `0x01` and the two `0x0100` writes are outside this list.

- `0x0302` = `0x32`
- `0x030d` = `0x50`
- `0x030e` = `0x02`
- `0x3001` = `0x00`
- `0x3004` = `0x00`
- `0x3005` = `0x00`
- `0x3006` = `0x04`
- `0x3011` = `0x0a`
- `0x3013` = `0x18`
- `0x3022` = `0x01`
- `0x3023` = `0x00`
- `0x302c` = `0x00`
- `0x302f` = `0x00`
- `0x3030` = `0x04`
- `0x3039` = `0x32`
- `0x303a` = `0x00`
- `0x303f` = `0x01`
- `0x3500` = `0x00`
- `0x3501` = `0x2a`
- `0x3502` = `0x90`
- `0x3503` = `0x08`
- `0x3505` = `0x8c`
- `0x3507` = `0x03`
- `0x3508` = `0x00`
- `0x3509` = `0x10`
- `0x3610` = `0x80`
- `0x3611` = `0xa0`
- `0x3620` = `0x6f`
- `0x3632` = `0x56`
- `0x3633` = `0x78`
- `0x3662` = `0x05`
- `0x3666` = `0x00`
- `0x366f` = `0x5a`
- `0x3680` = `0x84`
- `0x3712` = `0x80`
- `0x372d` = `0x22`
- `0x3731` = `0x80`
- `0x3732` = `0x30`
- `0x3778` = `0x00`
- `0x377d` = `0x22`
- `0x3788` = `0x02`
- `0x3789` = `0xa4`
- `0x378a` = `0x00`
- `0x378b` = `0x4a`
- `0x3799` = `0x20`
- `0x3800` = `0x00`
- `0x3801` = `0x00`
- `0x3802` = `0x00`
- `0x3803` = `0x00`
- `0x3804` = `0x05`
- `0x3805` = `0x0f`
- `0x3806` = `0x03`
- `0x3807` = `0x2f`
- `0x3808` = `0x05`
- `0x3809` = `0x00`
- `0x380a` = `0x03`
- `0x380b` = `0x20`
- `0x380c` = `0x02`
- `0x380d` = `0xd8`
- `0x380e` = `0x03`
- `0x380f` = `0x8e`
- `0x3810` = `0x00`
- `0x3811` = `0x08`
- `0x3812` = `0x00`
- `0x3813` = `0x08`
- `0x3814` = `0x11`
- `0x3815` = `0x11`
- `0x3820` = `0x40`
- `0x3821` = `0x00`
- `0x3881` = `0x42`
- `0x38b1` = `0x00`
- `0x3920` = `0xff`
- `0x4003` = `0x40`
- `0x4008` = `0x04`
- `0x4009` = `0x0b`
- `0x400c` = `0x00`
- `0x400d` = `0x07`
- `0x4010` = `0x40`
- `0x4043` = `0x40`
- `0x4307` = `0x30`
- `0x4317` = `0x00`
- `0x4501` = `0x00`
- `0x4507` = `0x00`
- `0x4509` = `0x00`
- `0x450a` = `0x08`
- `0x4601` = `0x04`
- `0x470f` = `0x00`
- `0x4f07` = `0x00`
- `0x4800` = `0x00`
- `0x5000` = `0x9f`
- `0x5001` = `0x00`
- `0x5e00` = `0x00`
- `0x5d00` = `0x07`
- `0x5d01` = `0x00`
