# ar2020 registers

Register map for the AR2020 driver in this folder. It is the 5120×3840 linear list that streamed on a Raspberry Pi 5, CAM/DISP 0.

Access is I2C address `0x36`. The register address is 16 bits. A value is either 8 bits or 16 bits, big-endian. The width is on each row below. The chip id is the 16-bit read at `0x0016`: `0x0653`.

The first row is not a register. Its value `2000` is a wait of `2000 × 200` to `2000 × 250` microseconds, 400 to 500 ms, before the writes. That is the delay in the list this mode came from.

## Picture

| Field | Value | Register |
| --- | --- | --- |
| Output width | 5120 | `0x034c` = `0x1400`, `X_OUTPUT_SIZE` |
| Output height | 3840 | `0x034e` = `0x0f00`, `Y_OUTPUT_SIZE` |
| X start | 8 | `0x0344` = `0x0008` |
| X end | 5127 | `0x0348` = `0x1407`. End minus start plus one is 5120 |
| Y start | 8 | `0x0346` = `0x0008` |
| Y end | 3847 | `0x034a` = `0x0f07`. End minus start plus one is 3840 |
| Increments | 1 | `0x0380`, `0x0382`, `0x0384`, `0x0386`, each `0x0001` |
| Binning | off | `0x0900` = `0x00`, `0x0901` = `0x11` |
| Data format | RAW10 | `0x0112` = `0x0a0a`, 16-bit |
| Bayer after mirror | RGGB | `0x0101` = `0x01`. Fourcc `pRAA` |
| Packed stride | 6400 bytes | 5120 × 10 / 8. `sizeimage` 24576000 |
| Lanes | 4 | `0x0114` = `0x03`. The 8-lane lists use `0x07` and are not this driver |
| Line length | 11760 | `0x0342` = `0x2df0` |
| Frame length | 3880 lines | `0x0340` = `0x0f28` |
| Horizontal blank the driver reports | 6640 | 11760 − 5120 |
| Vertical blank the driver reports | 40 | 3880 − 3840 |
| Exposure in the table | 3892 lines | `0x0202` = `0x0f34` |
| Link frequency | 860 MHz | Receiver log `Using a link rate of 1720 Mbps` |
| Clock the list was written for | 20 MHz | The crystal is on the module. GPIO 35 is not driven |

## Functions

### `0x0016` chip id

Read 16 bits. The driver accepts `0x0653` and rejects anything else. Probe prints `AR2020 id 0x0653`.

### `0x0100` mode

8-bit. `0x00` is standby. `0x01` is streaming. The list writes `0x00` near the start and `0x01` near the end. One more write follows the stream bit: `0x44d6` = `0xb206`. Keep that order. Stop writes `0x0100` = `0x00`.

### `0x0103` software reset

Defined as the software-reset address. This list does not write it. The reset word in the list is `0x301a`.

### `0x301a` reset register

16-bit. The list writes `0x0000`, and later `0x0008`. Both stay, in that order.

### `0x0101` mirror and flip

8-bit in this list, value `0x01`.

| Bit | Mask | Function |
| --- | --- | --- |
| 0 | `0x01` | Horizontal mirror. Set in the streamed list |
| 1 | `0x02` | Vertical flip. Clear in the streamed list |

The picture that streamed is mirrored and not flipped. With that mirror the bus format is `SRGGB10`, RGGB. A control that changes one bit should read the register, set or clear that bit, and write the whole value back. This driver writes `0x01` from the list and does not expose a flip control.

### `0x0104` group hold

8-bit. `0x01` holds exposure and gain. `0x00` releases them so both apply on the same frame. This linear list does not write `0x0104`. A two-exposure update writes `0x01`, then the gain and both exposure registers, then `0x00`.

### `0x0112` CSI data format

16-bit `0x0a0a`. Both bytes are 10. That is RAW10. The packed fourcc on the Pi receiver is `pRAA`.

### `0x0114` lane mode

8-bit `0x03` in this list. The lists that write `0x07` are 8-lane and are not used here. This connector has four data lanes, and the overlay lane list is `1 2 3 4`.

### PLL

These are the clock dividers in the streamed list. The list was written for a 20 MHz input. The module crystal is the input. Do not drive GPIO 35.

| Address | Value | Name |
| --- | --- | --- |
| `0x0304` | `0x0002` | `VT_PRE_PLL_CLK_DIV` |
| `0x0306` | `0x0067` | `VT_PLL_MULTIPLIER`, 103 |
| `0x0300` | `0x0006` | `VT_PIX_CLK_DIV` |
| `0x0302` | `0x0001` | `VT_SYS_CLK_DIV` |
| `0x030c` | `0x0007` | `OP_PRE_PLL_CLK_DIV` |
| `0x030e` | `0x0258` | `OP_PLL_MULTIPLIER`, 600 |
| `0x0308` | `0x0005` | `OP_PIX_CLK_DIV` |
| `0x030a` | `0x0002` | `OP_SYS_CLK_DIV` |

The driver programs a link frequency of 860 MHz. The receiver logged `Using a link rate of 1720 Mbps`. The pixel rate the driver reports is `860000000 × 2 × 4 / 10` = 688000000.

### `0x0342` line length, `0x0340` frame length

Both 16-bit. `0x0342` = `0x2df0` is 11760 pixel clocks. `0x0340` = `0x0f28` is 3880 lines. Vertical blank is `0x0340` minus the output height. A control that sets vertical blank writes `0x0340` = blank + 3840. The maximum frame length used with that control is `0xffff`.

### `0x0202` exposure

16-bit coarse integration time, in lines. The list writes `0x0f34`, 3892. A later exposure write replaces this value. The minimum used with the exposure control is 2. The maximum used with it is height + vertical blank − 4. For the blank in this list that maximum is 3876.

`0x0224` is the second exposure, used when two exposures are enabled. This linear list does not write `0x0224` or `0x0220`.

### `0x3062` analog gain

16-bit. This linear list does not write it. The gain control writes the value directly. The range used with that control is 0 to 127, step 1, default `0x20`.

When two exposures are active, the same address holds both gains: the high byte is the short gain and the low byte is the long gain. Each byte is still limited to 127. Write `0x0104` = `0x01` first and `0x0104` = `0x00` after the gain and both exposure registers.

### `0x3060` gain table

16-bit `GAIN_TABLE_CTRL`. The list writes it three times, in this order: `0xff01`, then `0x0000`, then `0xff01`. Keep all three.

### `0x3042` T1 to T2 distance

Not written by this list. On the two-exposure lists, bits 14:0 are the line distance between the exposures, and the short-exposure maximum used there is that distance minus 4.

### MIPI timing

8-bit timing bytes `0x0800` through `0x082c`, then 16-bit `0x3f06`, `0x3f0a`, `0x3f0c`, `0x3f20`, and `0x3f1e`. They are the PHY timing for this 4-lane rate. Leave them as written.

### Sequencer and analog rows

`DYNAMIC_SEQRAM_*`, `DAC_LD_*`, and the other rows of that kind are analog and sequencer data. They are listed below in write order and are not decoded bit by bit. Duplicate addresses are later revisions. Keep every row, including the repeats.

## Write order

741 rows, in the order the driver writes them. Width is 8 or 16. A delay row has no width.

- delay `2000`
- `0x44d6` = `0xf206` (16-bit) `DAC_LD_32_33`
- `0x0100` = `0x00` (8-bit) `MODE_SELECT`
- `0x0304` = `0x0002` (16-bit) `VT_PRE_PLL_CLK_DIV`
- `0x0306` = `0x0067` (16-bit) `VT_PLL_MULTIPLIER`
- `0x0300` = `0x0006` (16-bit) `VT_PIX_CLK_DIV`
- `0x0302` = `0x0001` (16-bit) `VT_SYS_CLK_DIV`
- `0x030c` = `0x0007` (16-bit) `OP_PRE_PLL_CLK_DIV`
- `0x030e` = `0x0258` (16-bit) `OP_PLL_MULTIPLIER`
- `0x0308` = `0x0005` (16-bit) `OP_PIX_CLK_DIV`
- `0x030a` = `0x0002` (16-bit) `OP_SYS_CLK_DIV`
- `0x0344` = `0x0008` (16-bit) `X_ADDR_START`
- `0x0348` = `0x1407` (16-bit) `X_ADDR_END`
- `0x0346` = `0x0008` (16-bit) `Y_ADDR_START`
- `0x034a` = `0x0f07` (16-bit) `Y_ADDR_END`
- `0x034c` = `0x1400` (16-bit) `X_OUTPUT_SIZE`
- `0x034e` = `0x0f00` (16-bit) `Y_OUTPUT_SIZE`
- `0x0380` = `0x0001` (16-bit) `X_EVEN_INC`
- `0x0382` = `0x0001` (16-bit) `X_ODD_INC`
- `0x0384` = `0x0001` (16-bit) `Y_EVEN_INC`
- `0x0386` = `0x0001` (16-bit) `Y_ODD_INC`
- `0x0900` = `0x00` (8-bit) `BINNING_MODE`
- `0x0901` = `0x11` (8-bit) `BINNING_TYPE`
- `0x0342` = `0x2df0` (16-bit) `LINE_LENGTH_PCK`
- `0x0340` = `0x0f28` (16-bit) `FRAME_LENGTH_LINES`
- `0x0202` = `0x0f34` (16-bit) `COARSE_INTEGRATION_TIME`
- `0x0112` = `0x0a0a` (16-bit) `CSI_DATA_FORMAT`
- `0x0114` = `0x03` (8-bit) `CSI_LANE_MODE`
- `0x0800` = `0x10` (8-bit) `TCLK_POST`
- `0x0801` = `0x09` (8-bit) `THS_PREPARE`
- `0x0802` = `0x11` (8-bit) `THS_ZERO_MIN`
- `0x0803` = `0x0c` (8-bit) `THS_TRAIL`
- `0x0804` = `0x0f` (8-bit) `TCLK_TRAIL_MIN`
- `0x0805` = `0x08` (8-bit) `TCLK_PREPARE`
- `0x0806` = `0x34` (8-bit) `TCLK_ZERO`
- `0x0807` = `0x0a` (8-bit) `TLPX`
- `0x082a` = `0x15` (8-bit) `TWAKEUP`
- `0x082b` = `0x11` (8-bit) `TINIT`
- `0x082c` = `0x13` (8-bit) `THS_EXIT`
- `0x3f06` = `0x00c0` (16-bit) `MIPI_TIMING_2`
- `0x3f0a` = `0xa000` (16-bit) `MIPI_TIMING_4`
- `0x3f0c` = `0x000e` (16-bit) `MIPI_TIMING_5`
- `0x3f20` = `0x8080` (16-bit) `MIPI_PHY_TRIM_MSB`
- `0x3f1e` = `0x0004` (16-bit) `MIPI_PHY_TRIM_LSB`
- `0x4000` = `0x0115` (16-bit) `DYNAMIC_SEQRAM_00`
- `0x4002` = `0x1b26` (16-bit) `DYNAMIC_SEQRAM_02`
- `0x4004` = `0x3fff` (16-bit) `DYNAMIC_SEQRAM_04`
- `0x4006` = `0xffff` (16-bit) `DYNAMIC_SEQRAM_06`
- `0x4008` = `0x0a35` (16-bit) `DYNAMIC_SEQRAM_08`
- `0x400a` = `0x10ef` (16-bit) `DYNAMIC_SEQRAM_0A`
- `0x400c` = `0x3003` (16-bit) `DYNAMIC_SEQRAM_0C`
- `0x400e` = `0x30d8` (16-bit) `DYNAMIC_SEQRAM_0E`
- `0x4010` = `0xf003` (16-bit) `DYNAMIC_SEQRAM_10`
- `0x4012` = `0xb5f0` (16-bit) `DYNAMIC_SEQRAM_12`
- `0x4014` = `0x0085` (16-bit) `DYNAMIC_SEQRAM_14`
- `0x4016` = `0xf004` (16-bit) `DYNAMIC_SEQRAM_16`
- `0x4018` = `0x9a89` (16-bit) `DYNAMIC_SEQRAM_18`
- `0x401a` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_1A`
- `0x401c` = `0x9997` (16-bit) `DYNAMIC_SEQRAM_1C`
- `0x401e` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_1E`
- `0x4020` = `0x30c0` (16-bit) `DYNAMIC_SEQRAM_20`
- `0x4022` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_22`
- `0x4024` = `0x82f0` (16-bit) `DYNAMIC_SEQRAM_24`
- `0x4026` = `0x0030` (16-bit) `DYNAMIC_SEQRAM_26`
- `0x4028` = `0x18f0` (16-bit) `DYNAMIC_SEQRAM_28`
- `0x402a` = `0x0320` (16-bit) `DYNAMIC_SEQRAM_2A`
- `0x402c` = `0x58f0` (16-bit) `DYNAMIC_SEQRAM_2C`
- `0x402e` = `0x089c` (16-bit) `DYNAMIC_SEQRAM_2E`
- `0x4030` = `0xf010` (16-bit) `DYNAMIC_SEQRAM_30`
- `0x4032` = `0x99b6` (16-bit) `DYNAMIC_SEQRAM_32`
- `0x4034` = `0xf003` (16-bit) `DYNAMIC_SEQRAM_34`
- `0x4036` = `0xb498` (16-bit) `DYNAMIC_SEQRAM_36`
- `0x4038` = `0xa096` (16-bit) `DYNAMIC_SEQRAM_38`
- `0x403a` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_3A`
- `0x403c` = `0xa2f0` (16-bit) `DYNAMIC_SEQRAM_3C`
- `0x403e` = `0x00a2` (16-bit) `DYNAMIC_SEQRAM_3E`
- `0x4040` = `0xf008` (16-bit) `DYNAMIC_SEQRAM_40`
- `0x4042` = `0x9df0` (16-bit) `DYNAMIC_SEQRAM_42`
- `0x4044` = `0x209d` (16-bit) `DYNAMIC_SEQRAM_44`
- `0x4046` = `0x8c08` (16-bit) `DYNAMIC_SEQRAM_46`
- `0x4048` = `0x08f0` (16-bit) `DYNAMIC_SEQRAM_48`
- `0x404a` = `0x0036` (16-bit) `DYNAMIC_SEQRAM_4A`
- `0x404c` = `0x008f` (16-bit) `DYNAMIC_SEQRAM_4C`
- `0x404e` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_4E`
- `0x4050` = `0x88f0` (16-bit) `DYNAMIC_SEQRAM_50`
- `0x4052` = `0x0488` (16-bit) `DYNAMIC_SEQRAM_52`
- `0x4054` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_54`
- `0x4056` = `0x3600` (16-bit) `DYNAMIC_SEQRAM_56`
- `0x4058` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_58`
- `0x405a` = `0x83f0` (16-bit) `DYNAMIC_SEQRAM_5A`
- `0x405c` = `0x0290` (16-bit) `DYNAMIC_SEQRAM_5C`
- `0x405e` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_5E`
- `0x4060` = `0x8bf0` (16-bit) `DYNAMIC_SEQRAM_60`
- `0x4062` = `0x2ea3` (16-bit) `DYNAMIC_SEQRAM_62`
- `0x4064` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_64`
- `0x4066` = `0xa3f0` (16-bit) `DYNAMIC_SEQRAM_66`
- `0x4068` = `0x089d` (16-bit) `DYNAMIC_SEQRAM_68`
- `0x406a` = `0xf075` (16-bit) `DYNAMIC_SEQRAM_6A`
- `0x406c` = `0x3003` (16-bit) `DYNAMIC_SEQRAM_6C`
- `0x406e` = `0x4070` (16-bit) `DYNAMIC_SEQRAM_6E`
- `0x4070` = `0x216d` (16-bit) `DYNAMIC_SEQRAM_70`
- `0x4072` = `0x1cf6` (16-bit) `DYNAMIC_SEQRAM_72`
- `0x4074` = `0x8b00` (16-bit) `DYNAMIC_SEQRAM_74`
- `0x4076` = `0x5186` (16-bit) `DYNAMIC_SEQRAM_76`
- `0x4078` = `0x1300` (16-bit) `DYNAMIC_SEQRAM_78`
- `0x407a` = `0x0205` (16-bit) `DYNAMIC_SEQRAM_7A`
- `0x407c` = `0x36d8` (16-bit) `DYNAMIC_SEQRAM_7C`
- `0x407e` = `0x9fb7` (16-bit) `DYNAMIC_SEQRAM_7E`
- `0x4080` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_80`
- `0x4082` = `0x8387` (16-bit) `DYNAMIC_SEQRAM_82`
- `0x4084` = `0xf006` (16-bit) `DYNAMIC_SEQRAM_84`
- `0x4086` = `0x8702` (16-bit) `DYNAMIC_SEQRAM_86`
- `0x4088` = `0x0d02` (16-bit) `DYNAMIC_SEQRAM_88`
- `0x408a` = `0x05f0` (16-bit) `DYNAMIC_SEQRAM_8A`
- `0x408c` = `0x0383` (16-bit) `DYNAMIC_SEQRAM_8C`
- `0x408e` = `0xf001` (16-bit) `DYNAMIC_SEQRAM_8E`
- `0x4090` = `0x87f0` (16-bit) `DYNAMIC_SEQRAM_90`
- `0x4092` = `0x0336` (16-bit) `DYNAMIC_SEQRAM_92`
- `0x4094` = `0xd887` (16-bit) `DYNAMIC_SEQRAM_94`
- `0x4096` = `0x020d` (16-bit) `DYNAMIC_SEQRAM_96`
- `0x4098` = `0xf14f` (16-bit) `DYNAMIC_SEQRAM_98`
- `0x409a` = `0xb79f` (16-bit) `DYNAMIC_SEQRAM_9A`
- `0x409c` = `0x1300` (16-bit) `DYNAMIC_SEQRAM_9C`
- `0x409e` = `0xf012` (16-bit) `DYNAMIC_SEQRAM_9E`
- `0x40a0` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_A0`
- `0x40a2` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_A2`
- `0x40a4` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_A4`
- `0x40a6` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_A6`
- `0x40a8` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_A8`
- `0x40aa` = `0x0401` (16-bit) `DYNAMIC_SEQRAM_AA`
- `0x40ac` = `0xf008` (16-bit) `DYNAMIC_SEQRAM_AC`
- `0x40ae` = `0x82f0` (16-bit) `DYNAMIC_SEQRAM_AE`
- `0x40b0` = `0x0883` (16-bit) `DYNAMIC_SEQRAM_B0`
- `0x40b2` = `0xf009` (16-bit) `DYNAMIC_SEQRAM_B2`
- `0x40b4` = `0x85f0` (16-bit) `DYNAMIC_SEQRAM_B4`
- `0x40b6` = `0x2985` (16-bit) `DYNAMIC_SEQRAM_B6`
- `0x40b8` = `0x87f0` (16-bit) `DYNAMIC_SEQRAM_B8`
- `0x40ba` = `0x2a87` (16-bit) `DYNAMIC_SEQRAM_BA`
- `0x40bc` = `0xf63e` (16-bit) `DYNAMIC_SEQRAM_BC`
- `0x40be` = `0x88f0` (16-bit) `DYNAMIC_SEQRAM_BE`
- `0x40c0` = `0x0801` (16-bit) `DYNAMIC_SEQRAM_C0`
- `0x40c2` = `0x40f0` (16-bit) `DYNAMIC_SEQRAM_C2`
- `0x40c4` = `0x0800` (16-bit) `DYNAMIC_SEQRAM_C4`
- `0x40c6` = `0x48f0` (16-bit) `DYNAMIC_SEQRAM_C6`
- `0x40c8` = `0x0882` (16-bit) `DYNAMIC_SEQRAM_C8`
- `0x40ca` = `0xf008` (16-bit) `DYNAMIC_SEQRAM_CA`
- `0x40cc` = `0x0401` (16-bit) `DYNAMIC_SEQRAM_CC`
- `0x40ce` = `0xf008` (16-bit) `DYNAMIC_SEQRAM_CE`
- `0x40d0` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_D0`
- `0x40d2` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_D2`
- `0x40d4` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_D4`
- `0x40d6` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_D6`
- `0x40d8` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_D8`
- `0x40da` = `0x0401` (16-bit) `DYNAMIC_SEQRAM_DA`
- `0x40dc` = `0xf015` (16-bit) `DYNAMIC_SEQRAM_DC`
- `0x40de` = `0x002c` (16-bit) `DYNAMIC_SEQRAM_DE`
- `0x40e0` = `0xf00e` (16-bit) `DYNAMIC_SEQRAM_E0`
- `0x40e2` = `0x85f0` (16-bit) `DYNAMIC_SEQRAM_E2`
- `0x40e4` = `0x0687` (16-bit) `DYNAMIC_SEQRAM_E4`
- `0x40e6` = `0xf002` (16-bit) `DYNAMIC_SEQRAM_E6`
- `0x40e8` = `0x87f0` (16-bit) `DYNAMIC_SEQRAM_E8`
- `0x40ea` = `0x61e8` (16-bit) `DYNAMIC_SEQRAM_EA`
- `0x40ec` = `0x3900` (16-bit) `DYNAMIC_SEQRAM_EC`
- `0x40ee` = `0xf005` (16-bit) `DYNAMIC_SEQRAM_EE`
- `0x40f0` = `0x3480` (16-bit) `DYNAMIC_SEQRAM_F0`
- `0x40f2` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_F2`
- `0x40f4` = `0x3240` (16-bit) `DYNAMIC_SEQRAM_F4`
- `0x40f6` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_F6`
- `0x40f8` = `0x3900` (16-bit) `DYNAMIC_SEQRAM_F8`
- `0x40fa` = `0xf00e` (16-bit) `DYNAMIC_SEQRAM_FA`
- `0x40fc` = `0x3900` (16-bit) `DYNAMIC_SEQRAM_FC`
- `0x40fe` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_FE`
- `0x4100` = `0x3240` (16-bit) `DYNAMIC_SEQRAM_100`
- `0x4102` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_102`
- `0x4104` = `0x3480` (16-bit) `DYNAMIC_SEQRAM_104`
- `0x4106` = `0xf005` (16-bit) `DYNAMIC_SEQRAM_106`
- `0x4108` = `0xc0ee` (16-bit) `DYNAMIC_SEQRAM_108`
- `0x410a` = `0xf004` (16-bit) `DYNAMIC_SEQRAM_10A`
- `0x410c` = `0x3900` (16-bit) `DYNAMIC_SEQRAM_10C`
- `0x410e` = `0xf003` (16-bit) `DYNAMIC_SEQRAM_10E`
- `0x4110` = `0xb0f0` (16-bit) `DYNAMIC_SEQRAM_110`
- `0x4112` = `0x0083` (16-bit) `DYNAMIC_SEQRAM_112`
- `0x4114` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_114`
- `0x4116` = `0x86f0` (16-bit) `DYNAMIC_SEQRAM_116`
- `0x4118` = `0x0086` (16-bit) `DYNAMIC_SEQRAM_118`
- `0x411a` = `0xf089` (16-bit) `DYNAMIC_SEQRAM_11A`
- `0x411c` = `0xb0f0` (16-bit) `DYNAMIC_SEQRAM_11C`
- `0x411e` = `0x00e9` (16-bit) `DYNAMIC_SEQRAM_11E`
- `0x4120` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_120`
- `0x4122` = `0x8af0` (16-bit) `DYNAMIC_SEQRAM_122`
- `0x4124` = `0x0000` (16-bit) `DYNAMIC_SEQRAM_124`
- `0x4126` = `0x05f0` (16-bit) `DYNAMIC_SEQRAM_126`
- `0x4128` = `0x00e0` (16-bit) `DYNAMIC_SEQRAM_128`
- `0x412a` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_12A`
- `0x412c` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_12C`
- `0x412e` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_12E`
- `0x4130` = `0x0a35` (16-bit) `DYNAMIC_SEQRAM_130`
- `0x4132` = `0x10ef` (16-bit) `DYNAMIC_SEQRAM_132`
- `0x4134` = `0x3003` (16-bit) `DYNAMIC_SEQRAM_134`
- `0x4136` = `0x30d8` (16-bit) `DYNAMIC_SEQRAM_136`
- `0x4138` = `0xf005` (16-bit) `DYNAMIC_SEQRAM_138`
- `0x413a` = `0x85f0` (16-bit) `DYNAMIC_SEQRAM_13A`
- `0x413c` = `0x049a` (16-bit) `DYNAMIC_SEQRAM_13C`
- `0x413e` = `0x89f0` (16-bit) `DYNAMIC_SEQRAM_13E`
- `0x4140` = `0x0099` (16-bit) `DYNAMIC_SEQRAM_140`
- `0x4142` = `0x97f0` (16-bit) `DYNAMIC_SEQRAM_142`
- `0x4144` = `0x0030` (16-bit) `DYNAMIC_SEQRAM_144`
- `0x4146` = `0xc0f0` (16-bit) `DYNAMIC_SEQRAM_146`
- `0x4148` = `0x0082` (16-bit) `DYNAMIC_SEQRAM_148`
- `0x414a` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_14A`
- `0x414c` = `0x3018` (16-bit) `DYNAMIC_SEQRAM_14C`
- `0x414e` = `0xf002` (16-bit) `DYNAMIC_SEQRAM_14E`
- `0x4150` = `0xb520` (16-bit) `DYNAMIC_SEQRAM_150`
- `0x4152` = `0x58f0` (16-bit) `DYNAMIC_SEQRAM_152`
- `0x4154` = `0x089c` (16-bit) `DYNAMIC_SEQRAM_154`
- `0x4156` = `0xf010` (16-bit) `DYNAMIC_SEQRAM_156`
- `0x4158` = `0x99b6` (16-bit) `DYNAMIC_SEQRAM_158`
- `0x415a` = `0xf003` (16-bit) `DYNAMIC_SEQRAM_15A`
- `0x415c` = `0xb498` (16-bit) `DYNAMIC_SEQRAM_15C`
- `0x415e` = `0xa096` (16-bit) `DYNAMIC_SEQRAM_15E`
- `0x4160` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_160`
- `0x4162` = `0xa2f0` (16-bit) `DYNAMIC_SEQRAM_162`
- `0x4164` = `0x00a2` (16-bit) `DYNAMIC_SEQRAM_164`
- `0x4166` = `0xf008` (16-bit) `DYNAMIC_SEQRAM_166`
- `0x4168` = `0x9df0` (16-bit) `DYNAMIC_SEQRAM_168`
- `0x416a` = `0x209d` (16-bit) `DYNAMIC_SEQRAM_16A`
- `0x416c` = `0x8c08` (16-bit) `DYNAMIC_SEQRAM_16C`
- `0x416e` = `0x08f0` (16-bit) `DYNAMIC_SEQRAM_16E`
- `0x4170` = `0x0036` (16-bit) `DYNAMIC_SEQRAM_170`
- `0x4172` = `0x008f` (16-bit) `DYNAMIC_SEQRAM_172`
- `0x4174` = `0x88f0` (16-bit) `DYNAMIC_SEQRAM_174`
- `0x4176` = `0x0188` (16-bit) `DYNAMIC_SEQRAM_176`
- `0x4178` = `0x3600` (16-bit) `DYNAMIC_SEQRAM_178`
- `0x417a` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_17A`
- `0x417c` = `0x83f0` (16-bit) `DYNAMIC_SEQRAM_17C`
- `0x417e` = `0x0290` (16-bit) `DYNAMIC_SEQRAM_17E`
- `0x4180` = `0xf001` (16-bit) `DYNAMIC_SEQRAM_180`
- `0x4182` = `0x8bf0` (16-bit) `DYNAMIC_SEQRAM_182`
- `0x4184` = `0x2da3` (16-bit) `DYNAMIC_SEQRAM_184`
- `0x4186` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_186`
- `0x4188` = `0xa3f0` (16-bit) `DYNAMIC_SEQRAM_188`
- `0x418a` = `0x089d` (16-bit) `DYNAMIC_SEQRAM_18A`
- `0x418c` = `0xf06d` (16-bit) `DYNAMIC_SEQRAM_18C`
- `0x418e` = `0x4070` (16-bit) `DYNAMIC_SEQRAM_18E`
- `0x4190` = `0x3003` (16-bit) `DYNAMIC_SEQRAM_190`
- `0x4192` = `0x214d` (16-bit) `DYNAMIC_SEQRAM_192`
- `0x4194` = `0x1ff6` (16-bit) `DYNAMIC_SEQRAM_194`
- `0x4196` = `0x0851` (16-bit) `DYNAMIC_SEQRAM_196`
- `0x4198` = `0x0245` (16-bit) `DYNAMIC_SEQRAM_198`
- `0x419a` = `0x20a0` (16-bit) `DYNAMIC_SEQRAM_19A`
- `0x419c` = `0x36d8` (16-bit) `DYNAMIC_SEQRAM_19C`
- `0x419e` = `0xb783` (16-bit) `DYNAMIC_SEQRAM_19E`
- `0x41a0` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_1A0`
- `0x41a2` = `0x87f0` (16-bit) `DYNAMIC_SEQRAM_1A2`
- `0x41a4` = `0x0087` (16-bit) `DYNAMIC_SEQRAM_1A4`
- `0x41a6` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_1A6`
- `0x41a8` = `0x36d8` (16-bit) `DYNAMIC_SEQRAM_1A8`
- `0x41aa` = `0x020d` (16-bit) `DYNAMIC_SEQRAM_1AA`
- `0x41ac` = `0x0205` (16-bit) `DYNAMIC_SEQRAM_1AC`
- `0x41ae` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_1AE`
- `0x41b0` = `0x36d8` (16-bit) `DYNAMIC_SEQRAM_1B0`
- `0x41b2` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_1B2`
- `0x41b4` = `0x83f0` (16-bit) `DYNAMIC_SEQRAM_1B4`
- `0x41b6` = `0x0087` (16-bit) `DYNAMIC_SEQRAM_1B6`
- `0x41b8` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_1B8`
- `0x41ba` = `0x87f0` (16-bit) `DYNAMIC_SEQRAM_1BA`
- `0x41bc` = `0x0036` (16-bit) `DYNAMIC_SEQRAM_1BC`
- `0x41be` = `0xd802` (16-bit) `DYNAMIC_SEQRAM_1BE`
- `0x41c0` = `0x0d02` (16-bit) `DYNAMIC_SEQRAM_1C0`
- `0x41c2` = `0x05f0` (16-bit) `DYNAMIC_SEQRAM_1C2`
- `0x41c4` = `0x0036` (16-bit) `DYNAMIC_SEQRAM_1C4`
- `0x41c6` = `0xd8f0` (16-bit) `DYNAMIC_SEQRAM_1C6`
- `0x41c8` = `0x0083` (16-bit) `DYNAMIC_SEQRAM_1C8`
- `0x41ca` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_1CA`
- `0x41cc` = `0x87f0` (16-bit) `DYNAMIC_SEQRAM_1CC`
- `0x41ce` = `0x0087` (16-bit) `DYNAMIC_SEQRAM_1CE`
- `0x41d0` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_1D0`
- `0x41d2` = `0x36d8` (16-bit) `DYNAMIC_SEQRAM_1D2`
- `0x41d4` = `0x020d` (16-bit) `DYNAMIC_SEQRAM_1D4`
- `0x41d6` = `0x0205` (16-bit) `DYNAMIC_SEQRAM_1D6`
- `0x41d8` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_1D8`
- `0x41da` = `0x36d8` (16-bit) `DYNAMIC_SEQRAM_1DA`
- `0x41dc` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_1DC`
- `0x41de` = `0x83f0` (16-bit) `DYNAMIC_SEQRAM_1DE`
- `0x41e0` = `0x0087` (16-bit) `DYNAMIC_SEQRAM_1E0`
- `0x41e2` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_1E2`
- `0x41e4` = `0x87f0` (16-bit) `DYNAMIC_SEQRAM_1E4`
- `0x41e6` = `0x0036` (16-bit) `DYNAMIC_SEQRAM_1E6`
- `0x41e8` = `0xd802` (16-bit) `DYNAMIC_SEQRAM_1E8`
- `0x41ea` = `0x0df1` (16-bit) `DYNAMIC_SEQRAM_1EA`
- `0x41ec` = `0x4fb7` (16-bit) `DYNAMIC_SEQRAM_1EC`
- `0x41ee` = `0x9f13` (16-bit) `DYNAMIC_SEQRAM_1EE`
- `0x41f0` = `0x00f0` (16-bit) `DYNAMIC_SEQRAM_1F0`
- `0x41f2` = `0x12e0` (16-bit) `DYNAMIC_SEQRAM_1F2`
- `0x41f4` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_1F4`
- `0x41f6` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_1F6`
- `0x41f8` = `0x9f13` (16-bit) `DYNAMIC_SEQRAM_1F8`
- `0x41fa` = `0x0041` (16-bit) `DYNAMIC_SEQRAM_1FA`
- `0x41fc` = `0x80f1` (16-bit) `DYNAMIC_SEQRAM_1FC`
- `0x41fe` = `0x30b8` (16-bit) `DYNAMIC_SEQRAM_1FE`
- `0x4200` = `0xf00d` (16-bit) `DYNAMIC_SEQRAM_200`
- `0x4202` = `0x1300` (16-bit) `DYNAMIC_SEQRAM_202`
- `0x4204` = `0xf03d` (16-bit) `DYNAMIC_SEQRAM_204`
- `0x4206` = `0x9ff0` (16-bit) `DYNAMIC_SEQRAM_206`
- `0x4208` = `0x00b7` (16-bit) `DYNAMIC_SEQRAM_208`
- `0x420a` = `0xf006` (16-bit) `DYNAMIC_SEQRAM_20A`
- `0x420c` = `0x0035` (16-bit) `DYNAMIC_SEQRAM_20C`
- `0x420e` = `0x10af` (16-bit) `DYNAMIC_SEQRAM_20E`
- `0x4210` = `0x3003` (16-bit) `DYNAMIC_SEQRAM_210`
- `0x4212` = `0x30c0` (16-bit) `DYNAMIC_SEQRAM_212`
- `0x4214` = `0xb2f0` (16-bit) `DYNAMIC_SEQRAM_214`
- `0x4216` = `0x01b5` (16-bit) `DYNAMIC_SEQRAM_216`
- `0x4218` = `0xf001` (16-bit) `DYNAMIC_SEQRAM_218`
- `0x421a` = `0x85f0` (16-bit) `DYNAMIC_SEQRAM_21A`
- `0x421c` = `0x0292` (16-bit) `DYNAMIC_SEQRAM_21C`
- `0x421e` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_21E`
- `0x4220` = `0x9a8b` (16-bit) `DYNAMIC_SEQRAM_220`
- `0x4222` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_222`
- `0x4224` = `0x9997` (16-bit) `DYNAMIC_SEQRAM_224`
- `0x4226` = `0xf007` (16-bit) `DYNAMIC_SEQRAM_226`
- `0x4228` = `0xb6f0` (16-bit) `DYNAMIC_SEQRAM_228`
- `0x422a` = `0x0020` (16-bit) `DYNAMIC_SEQRAM_22A`
- `0x422c` = `0x5830` (16-bit) `DYNAMIC_SEQRAM_22C`
- `0x422e` = `0xc040` (16-bit) `DYNAMIC_SEQRAM_22E`
- `0x4230` = `0x1282` (16-bit) `DYNAMIC_SEQRAM_230`
- `0x4232` = `0xf005` (16-bit) `DYNAMIC_SEQRAM_232`
- `0x4234` = `0x9cf0` (16-bit) `DYNAMIC_SEQRAM_234`
- `0x4236` = `0x01b2` (16-bit) `DYNAMIC_SEQRAM_236`
- `0x4238` = `0xf008` (16-bit) `DYNAMIC_SEQRAM_238`
- `0x423a` = `0xb8f0` (16-bit) `DYNAMIC_SEQRAM_23A`
- `0x423c` = `0x0799` (16-bit) `DYNAMIC_SEQRAM_23C`
- `0x423e` = `0xf005` (16-bit) `DYNAMIC_SEQRAM_23E`
- `0x4240` = `0x98f0` (16-bit) `DYNAMIC_SEQRAM_240`
- `0x4242` = `0x0296` (16-bit) `DYNAMIC_SEQRAM_242`
- `0x4244` = `0xa2f0` (16-bit) `DYNAMIC_SEQRAM_244`
- `0x4246` = `0x00a2` (16-bit) `DYNAMIC_SEQRAM_246`
- `0x4248` = `0xf008` (16-bit) `DYNAMIC_SEQRAM_248`
- `0x424a` = `0x9df0` (16-bit) `DYNAMIC_SEQRAM_24A`
- `0x424c` = `0x02a1` (16-bit) `DYNAMIC_SEQRAM_24C`
- `0x424e` = `0xf01f` (16-bit) `DYNAMIC_SEQRAM_24E`
- `0x4250` = `0x1009` (16-bit) `DYNAMIC_SEQRAM_250`
- `0x4252` = `0x2220` (16-bit) `DYNAMIC_SEQRAM_252`
- `0x4254` = `0x0808` (16-bit) `DYNAMIC_SEQRAM_254`
- `0x4256` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_256`
- `0x4258` = `0x3600` (16-bit) `DYNAMIC_SEQRAM_258`
- `0x425a` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_25A`
- `0x425c` = `0x88f0` (16-bit) `DYNAMIC_SEQRAM_25C`
- `0x425e` = `0x0788` (16-bit) `DYNAMIC_SEQRAM_25E`
- `0x4260` = `0x3600` (16-bit) `DYNAMIC_SEQRAM_260`
- `0x4262` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_262`
- `0x4264` = `0x83f0` (16-bit) `DYNAMIC_SEQRAM_264`
- `0x4266` = `0x0290` (16-bit) `DYNAMIC_SEQRAM_266`
- `0x4268` = `0xf016` (16-bit) `DYNAMIC_SEQRAM_268`
- `0x426a` = `0x8bf0` (16-bit) `DYNAMIC_SEQRAM_26A`
- `0x426c` = `0x11a3` (16-bit) `DYNAMIC_SEQRAM_26C`
- `0x426e` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_26E`
- `0x4270` = `0xa3f0` (16-bit) `DYNAMIC_SEQRAM_270`
- `0x4272` = `0x089d` (16-bit) `DYNAMIC_SEQRAM_272`
- `0x4274` = `0xf002` (16-bit) `DYNAMIC_SEQRAM_274`
- `0x4276` = `0xa1f0` (16-bit) `DYNAMIC_SEQRAM_276`
- `0x4278` = `0x20a1` (16-bit) `DYNAMIC_SEQRAM_278`
- `0x427a` = `0xf006` (16-bit) `DYNAMIC_SEQRAM_27A`
- `0x427c` = `0x4300` (16-bit) `DYNAMIC_SEQRAM_27C`
- `0x427e` = `0xf049` (16-bit) `DYNAMIC_SEQRAM_27E`
- `0x4280` = `0x4014` (16-bit) `DYNAMIC_SEQRAM_280`
- `0x4282` = `0x8b8e` (16-bit) `DYNAMIC_SEQRAM_282`
- `0x4284` = `0x9df0` (16-bit) `DYNAMIC_SEQRAM_284`
- `0x4286` = `0x0802` (16-bit) `DYNAMIC_SEQRAM_286`
- `0x4288` = `0x02f0` (16-bit) `DYNAMIC_SEQRAM_288`
- `0x428a` = `0x00a6` (16-bit) `DYNAMIC_SEQRAM_28A`
- `0x428c` = `0xf013` (16-bit) `DYNAMIC_SEQRAM_28C`
- `0x428e` = `0xb283` (16-bit) `DYNAMIC_SEQRAM_28E`
- `0x4290` = `0x9c36` (16-bit) `DYNAMIC_SEQRAM_290`
- `0x4292` = `0x00f0` (16-bit) `DYNAMIC_SEQRAM_292`
- `0x4294` = `0x0636` (16-bit) `DYNAMIC_SEQRAM_294`
- `0x4296` = `0x009c` (16-bit) `DYNAMIC_SEQRAM_296`
- `0x4298` = `0xf008` (16-bit) `DYNAMIC_SEQRAM_298`
- `0x429a` = `0x8bf0` (16-bit) `DYNAMIC_SEQRAM_29A`
- `0x429c` = `0x0083` (16-bit) `DYNAMIC_SEQRAM_29C`
- `0x429e` = `0xa0f0` (16-bit) `DYNAMIC_SEQRAM_29E`
- `0x42a0` = `0x0630` (16-bit) `DYNAMIC_SEQRAM_2A0`
- `0x42a2` = `0x18f0` (16-bit) `DYNAMIC_SEQRAM_2A2`
- `0x42a4` = `0x02a3` (16-bit) `DYNAMIC_SEQRAM_2A4`
- `0x42a6` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_2A6`
- `0x42a8` = `0xa3f0` (16-bit) `DYNAMIC_SEQRAM_2A8`
- `0x42aa` = `0x0243` (16-bit) `DYNAMIC_SEQRAM_2AA`
- `0x42ac` = `0x00f0` (16-bit) `DYNAMIC_SEQRAM_2AC`
- `0x42ae` = `0x049d` (16-bit) `DYNAMIC_SEQRAM_2AE`
- `0x42b0` = `0xf078` (16-bit) `DYNAMIC_SEQRAM_2B0`
- `0x42b2` = `0x3018` (16-bit) `DYNAMIC_SEQRAM_2B2`
- `0x42b4` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_2B4`
- `0x42b6` = `0x9d82` (16-bit) `DYNAMIC_SEQRAM_2B6`
- `0x42b8` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_2B8`
- `0x42ba` = `0x9030` (16-bit) `DYNAMIC_SEQRAM_2BA`
- `0x42bc` = `0xc0f0` (16-bit) `DYNAMIC_SEQRAM_2BC`
- `0x42be` = `0x1130` (16-bit) `DYNAMIC_SEQRAM_2BE`
- `0x42c0` = `0xc0f0` (16-bit) `DYNAMIC_SEQRAM_2C0`
- `0x42c2` = `0x0082` (16-bit) `DYNAMIC_SEQRAM_2C2`
- `0x42c4` = `0xf001` (16-bit) `DYNAMIC_SEQRAM_2C4`
- `0x42c6` = `0x1009` (16-bit) `DYNAMIC_SEQRAM_2C6`
- `0x42c8` = `0xf02a` (16-bit) `DYNAMIC_SEQRAM_2C8`
- `0x42ca` = `0xa2f0` (16-bit) `DYNAMIC_SEQRAM_2CA`
- `0x42cc` = `0x00a2` (16-bit) `DYNAMIC_SEQRAM_2CC`
- `0x42ce` = `0x3018` (16-bit) `DYNAMIC_SEQRAM_2CE`
- `0x42d0` = `0xf007` (16-bit) `DYNAMIC_SEQRAM_2D0`
- `0x42d2` = `0x9df0` (16-bit) `DYNAMIC_SEQRAM_2D2`
- `0x42d4` = `0x1c8c` (16-bit) `DYNAMIC_SEQRAM_2D4`
- `0x42d6` = `0xf005` (16-bit) `DYNAMIC_SEQRAM_2D6`
- `0x42d8` = `0x301f` (16-bit) `DYNAMIC_SEQRAM_2D8`
- `0x42da` = `0x216d` (16-bit) `DYNAMIC_SEQRAM_2DA`
- `0x42dc` = `0x0a51` (16-bit) `DYNAMIC_SEQRAM_2DC`
- `0x42de` = `0x1fea` (16-bit) `DYNAMIC_SEQRAM_2DE`
- `0x42e0` = `0x8640` (16-bit) `DYNAMIC_SEQRAM_2E0`
- `0x42e2` = `0xe29f` (16-bit) `DYNAMIC_SEQRAM_2E2`
- `0x42e4` = `0xf009` (16-bit) `DYNAMIC_SEQRAM_2E4`
- `0x42e6` = `0x0005` (16-bit) `DYNAMIC_SEQRAM_2E6`
- `0x42e8` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_2E8`
- `0x42ea` = `0x30c0` (16-bit) `DYNAMIC_SEQRAM_2EA`
- `0x42ec` = `0xf001` (16-bit) `DYNAMIC_SEQRAM_2EC`
- `0x42ee` = `0x83f0` (16-bit) `DYNAMIC_SEQRAM_2EE`
- `0x42f0` = `0x0036` (16-bit) `DYNAMIC_SEQRAM_2F0`
- `0x42f2` = `0x00f0` (16-bit) `DYNAMIC_SEQRAM_2F2`
- `0x42f4` = `0x0087` (16-bit) `DYNAMIC_SEQRAM_2F4`
- `0x42f6` = `0xf007` (16-bit) `DYNAMIC_SEQRAM_2F6`
- `0x42f8` = `0x87f0` (16-bit) `DYNAMIC_SEQRAM_2F8`
- `0x42fa` = `0x0036` (16-bit) `DYNAMIC_SEQRAM_2FA`
- `0x42fc` = `0xc0f0` (16-bit) `DYNAMIC_SEQRAM_2FC`
- `0x42fe` = `0x0000` (16-bit) `DYNAMIC_SEQRAM_2FE`
- `0x4300` = `0x0df0` (16-bit) `DYNAMIC_SEQRAM_300`
- `0x4302` = `0x0000` (16-bit) `DYNAMIC_SEQRAM_302`
- `0x4304` = `0x05f0` (16-bit) `DYNAMIC_SEQRAM_304`
- `0x4306` = `0x0030` (16-bit) `DYNAMIC_SEQRAM_306`
- `0x4308` = `0xc0f0` (16-bit) `DYNAMIC_SEQRAM_308`
- `0x430a` = `0x0183` (16-bit) `DYNAMIC_SEQRAM_30A`
- `0x430c` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_30C`
- `0x430e` = `0x3600` (16-bit) `DYNAMIC_SEQRAM_30E`
- `0x4310` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_310`
- `0x4312` = `0x87f0` (16-bit) `DYNAMIC_SEQRAM_312`
- `0x4314` = `0x0787` (16-bit) `DYNAMIC_SEQRAM_314`
- `0x4316` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_316`
- `0x4318` = `0x36c0` (16-bit) `DYNAMIC_SEQRAM_318`
- `0x431a` = `0xf000` (16-bit) `DYNAMIC_SEQRAM_31A`
- `0x431c` = `0x000f` (16-bit) `DYNAMIC_SEQRAM_31C`
- `0x431e` = `0xf153` (16-bit) `DYNAMIC_SEQRAM_31E`
- `0x4320` = `0x4180` (16-bit) `DYNAMIC_SEQRAM_320`
- `0x4322` = `0x9f13` (16-bit) `DYNAMIC_SEQRAM_322`
- `0x4324` = `0x00f0` (16-bit) `DYNAMIC_SEQRAM_324`
- `0x4326` = `0x00e0` (16-bit) `DYNAMIC_SEQRAM_326`
- `0x4328` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_328`
- `0x432a` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_32A`
- `0x432c` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_32C`
- `0x432e` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_32E`
- `0x4330` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_330`
- `0x4332` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_332`
- `0x4334` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_334`
- `0x4336` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_336`
- `0x4338` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_338`
- `0x433a` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_33A`
- `0x433c` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_33C`
- `0x433e` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_33E`
- `0x4340` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_340`
- `0x4342` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_342`
- `0x4344` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_344`
- `0x4346` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_346`
- `0x4348` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_348`
- `0x434a` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_34A`
- `0x434c` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_34C`
- `0x434e` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_34E`
- `0x4350` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_350`
- `0x4352` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_352`
- `0x4354` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_354`
- `0x4356` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_356`
- `0x4358` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_358`
- `0x435a` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_35A`
- `0x435c` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_35C`
- `0x435e` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_35E`
- `0x4360` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_360`
- `0x4362` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_362`
- `0x4364` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_364`
- `0x4366` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_366`
- `0x4368` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_368`
- `0x436a` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_36A`
- `0x436c` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_36C`
- `0x436e` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_36E`
- `0x4370` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_370`
- `0x4372` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_372`
- `0x4374` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_374`
- `0x4376` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_376`
- `0x4378` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_378`
- `0x437a` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_37A`
- `0x437c` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_37C`
- `0x437e` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_37E`
- `0x4380` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_380`
- `0x4382` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_382`
- `0x4384` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_384`
- `0x4386` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_386`
- `0x4388` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_388`
- `0x438a` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_38A`
- `0x438c` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_38C`
- `0x438e` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_38E`
- `0x4390` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_390`
- `0x4392` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_392`
- `0x4394` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_394`
- `0x4396` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_396`
- `0x4398` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_398`
- `0x439a` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_39A`
- `0x439c` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_39C`
- `0x439e` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_39E`
- `0x43a0` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3A0`
- `0x43a2` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3A2`
- `0x43a4` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3A4`
- `0x43a6` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3A6`
- `0x43a8` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3A8`
- `0x43aa` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3AA`
- `0x43ac` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3AC`
- `0x43ae` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3AE`
- `0x43b0` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3B0`
- `0x43b2` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3B2`
- `0x43b4` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3B4`
- `0x43b6` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3B6`
- `0x43b8` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3B8`
- `0x43ba` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3BA`
- `0x43bc` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3BC`
- `0x43be` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3BE`
- `0x43c0` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3C0`
- `0x43c2` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3C2`
- `0x43c4` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3C4`
- `0x43c6` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3C6`
- `0x43c8` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3C8`
- `0x43ca` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3CA`
- `0x43cc` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3CC`
- `0x43ce` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3CE`
- `0x43d0` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3D0`
- `0x43d2` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3D2`
- `0x43d4` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3D4`
- `0x43d6` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3D6`
- `0x43d8` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3D8`
- `0x43da` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3DA`
- `0x43dc` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3DC`
- `0x43de` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3DE`
- `0x43e0` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3E0`
- `0x43e2` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3E2`
- `0x43e4` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3E4`
- `0x43e6` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3E6`
- `0x43e8` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3E8`
- `0x43ea` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3EA`
- `0x43ec` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3EC`
- `0x43ee` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3EE`
- `0x43f0` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3F0`
- `0x43f2` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3F2`
- `0x43f4` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3F4`
- `0x43f6` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3F6`
- `0x43f8` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3F8`
- `0x43fa` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3FA`
- `0x43fc` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3FC`
- `0x43fe` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_3FE`
- `0x4400` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_400`
- `0x4402` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_402`
- `0x4404` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_404`
- `0x4406` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_406`
- `0x4408` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_408`
- `0x440a` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_40A`
- `0x440c` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_40C`
- `0x440e` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_40E`
- `0x4410` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_410`
- `0x4412` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_412`
- `0x4414` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_414`
- `0x4416` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_416`
- `0x4418` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_418`
- `0x441a` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_41A`
- `0x441c` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_41C`
- `0x441e` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_41E`
- `0x4420` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_420`
- `0x4422` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_422`
- `0x4424` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_424`
- `0x4426` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_426`
- `0x4428` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_428`
- `0x442a` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_42A`
- `0x442c` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_42C`
- `0x442e` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_42E`
- `0x4430` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_430`
- `0x4432` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_432`
- `0x4434` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_434`
- `0x4436` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_436`
- `0x4438` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_438`
- `0x443a` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_43A`
- `0x443c` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_43C`
- `0x443e` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_43E`
- `0x4440` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_440`
- `0x4442` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_442`
- `0x4444` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_444`
- `0x4446` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_446`
- `0x4448` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_448`
- `0x444a` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_44A`
- `0x444c` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_44C`
- `0x444e` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_44E`
- `0x4450` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_450`
- `0x4452` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_452`
- `0x4454` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_454`
- `0x4456` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_456`
- `0x4458` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_458`
- `0x445a` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_45A`
- `0x445c` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_45C`
- `0x445e` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_45E`
- `0x4460` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_460`
- `0x4462` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_462`
- `0x4464` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_464`
- `0x4466` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_466`
- `0x4468` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_468`
- `0x446a` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_46A`
- `0x446c` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_46C`
- `0x446e` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_46E`
- `0x4470` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_470`
- `0x4472` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_472`
- `0x4474` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_474`
- `0x4476` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_476`
- `0x4478` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_478`
- `0x447a` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_47A`
- `0x447c` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_47C`
- `0x447e` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_47E`
- `0x4480` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_480`
- `0x4482` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_482`
- `0x4484` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_484`
- `0x4486` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_486`
- `0x4488` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_488`
- `0x448a` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_48A`
- `0x448c` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_48C`
- `0x448e` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_48E`
- `0x4490` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_490`
- `0x4492` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_492`
- `0x4494` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_494`
- `0x4496` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_496`
- `0x4498` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_498`
- `0x449a` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_49A`
- `0x449c` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_49C`
- `0x449e` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_49E`
- `0x44a0` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_4A0`
- `0x44a2` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_4A2`
- `0x44a4` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_4A4`
- `0x44a6` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_4A6`
- `0x44a8` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_4A8`
- `0x44aa` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_4AA`
- `0x44ac` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_4AC`
- `0x44ae` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_4AE`
- `0x44b0` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_4B0`
- `0x44b2` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_4B2`
- `0x44b4` = `0xe0e0` (16-bit) `DYNAMIC_SEQRAM_4B4`
- `0x5500` = `0x0000` (16-bit) `AGAIN_LUT0`
- `0x5502` = `0x0002` (16-bit) `AGAIN_LUT1`
- `0x5504` = `0x0006` (16-bit) `AGAIN_LUT2`
- `0x5506` = `0x0009` (16-bit) `AGAIN_LUT3`
- `0x5508` = `0x000f` (16-bit) `AGAIN_LUT4`
- `0x550a` = `0x0010` (16-bit) `AGAIN_LUT5`
- `0x550c` = `0x0011` (16-bit) `AGAIN_LUT6`
- `0x550e` = `0x0012` (16-bit) `AGAIN_LUT7`
- `0x5510` = `0x0019` (16-bit) `AGAIN_LUT8`
- `0x5512` = `0x0020` (16-bit) `AGAIN_LUT9`
- `0x5514` = `0x0021` (16-bit) `AGAIN_LUT10`
- `0x5516` = `0x0023` (16-bit) `AGAIN_LUT11`
- `0x5518` = `0x0026` (16-bit) `AGAIN_LUT12`
- `0x551a` = `0x002b` (16-bit) `AGAIN_LUT13`
- `0x551c` = `0x002f` (16-bit) `AGAIN_LUT14`
- `0x551e` = `0x0030` (16-bit) `AGAIN_LUT15`
- `0x5400` = `0x0100` (16-bit) `GT1_COARSE0`
- `0x5402` = `0x2106` (16-bit) `GT1_COARSE1`
- `0x5404` = `0x1101` (16-bit) `GT1_COARSE2`
- `0x5406` = `0x3106` (16-bit) `GT1_COARSE3`
- `0x5408` = `0x7100` (16-bit) `GT1_COARSE4`
- `0x540a` = `0x8107` (16-bit) `GT1_COARSE5`
- `0x540c` = `0xb101` (16-bit) `GT1_COARSE6`
- `0x540e` = `0xd101` (16-bit) `GT1_COARSE7`
- `0x5410` = `0xf12e` (16-bit) `GT1_COARSE8`
- `0x5412` = `0xf112` (16-bit) `GT1_COARSE9`
- `0x5414` = `0xf184` (16-bit) `GT1_COARSE10`
- `0x5416` = `0xf224` (16-bit) `GT1_COARSE11`
- `0x5418` = `0xf306` (16-bit) `GT1_COARSE12`
- `0x541a` = `0xf446` (16-bit) `GT1_COARSE13`
- `0x541c` = `0xf609` (16-bit) `GT1_COARSE14`
- `0x541e` = `0xf887` (16-bit) `GT1_COARSE15`
- `0x5420` = `0xfc0b` (16-bit) `GT1_COARSE16`
- `0x5422` = `0xfc0b` (16-bit) `GT1_COARSE17`
- `0x5424` = `0xfffa` (16-bit) `GT1_DCG_ATTN_SET0`
- `0x5426` = `0x5557` (16-bit) `GT1_DCG_ATTN_SET1`
- `0x5428` = `0x0005` (16-bit) `GT1_DCG_ATTN_SET2`
- `0x542a` = `0xa550` (16-bit) `GT1_ZONE_SET0`
- `0x542c` = `0xaaaa` (16-bit) `GT1_ZONE_SET1`
- `0x542e` = `0x000a` (16-bit) `GT1_ZONE_SET2`
- `0x5460` = `0x2269` (16-bit) `ZT1_REG0_ADDR`
- `0x5462` = `0x0b87` (16-bit) `ZT1_REG0_VALUE0`
- `0x5464` = `0x0b87` (16-bit) `ZT1_REG0_VALUE1`
- `0x5466` = `0x0983` (16-bit) `ZT1_REG0_VALUE2`
- `0x5498` = `0x225e` (16-bit) `ZT1_REG7_ADDR`
- `0x549a` = `0xbcaa` (16-bit) `ZT1_REG7_VALUE0`
- `0x549c` = `0xbcaa` (16-bit) `ZT1_REG7_VALUE1`
- `0x549e` = `0xbdaa` (16-bit) `ZT1_REG7_VALUE2`
- `0x3060` = `0xff01` (16-bit) `GAIN_TABLE_CTRL`
- `0x44ba` = `0x0050` (16-bit) `DAC_LD_4_5`
- `0x44bc` = `0xbcaa` (16-bit) `DAC_LD_6_7`
- `0x44c0` = `0x4070` (16-bit) `DAC_LD_10_11`
- `0x44c4` = `0x04d0` (16-bit) `DAC_LD_14_15`
- `0x44c6` = `0x17e2` (16-bit) `DAC_LD_16_17`
- `0x44c8` = `0xea43` (16-bit) `DAC_LD_18_19`
- `0x44ca` = `0x000e` (16-bit) `DAC_LD_20_21`
- `0x44cc` = `0x7777` (16-bit) `DAC_LD_22_23`
- `0x44ce` = `0x8ba4` (16-bit) `DAC_LD_24_25`
- `0x44d0` = `0x1735` (16-bit) `DAC_LD_26_27`
- `0x44d2` = `0x0b87` (16-bit) `DAC_LD_28_29`
- `0x44d4` = `0x0000` (16-bit) `DAC_LD_30_31`
- `0x44d6` = `0xf206` (16-bit) `DAC_LD_32_33`
- `0x44d8` = `0xaafa` (16-bit) `DAC_LD_34_35`
- `0x44da` = `0xe001` (16-bit) `DAC_LD_36_37`
- `0x44de` = `0x9bbc` (16-bit) `DAC_LD_40_41`
- `0x44e0` = `0x283c` (16-bit) `DAC_LD_42_43`
- `0x44e2` = `0x2821` (16-bit) `DAC_LD_44_45`
- `0x44e4` = `0x8000` (16-bit) `DAC_LD_46_47`
- `0x44e6` = `0x503f` (16-bit) `DAC_LD_48_49`
- `0x32a4` = `0x0000` (16-bit) `CRM_CTRL`
- `0x328e` = `0x0004` (16-bit) `ADDR_CTRL`
- `0x333c` = `0x0001` (16-bit) `DYNAMIC_CTRL`
- `0x301a` = `0x0000` (16-bit) `RESET_REGISTER`
- `0x3600` = `0x94df` (16-bit) `FDOC_CTRL`
- `0x3616` = `0x0000` (16-bit) `FDOC_CTRL2`
- `0x3700` = `0x0001` (16-bit) `PIX_DEF_ID`
- `0x3980` = `0x0003` (16-bit) `PIX_DEF_CORR`
- `0x36c0` = `0x0001` (16-bit) `DIGITAL_GAIN_CTRL`
- `0x36de` = `0x002a` (16-bit) `DATA_PEDESTAL1`
- `0x301a` = `0x0008` (16-bit) `RESET_REGISTER`
- `0x3060` = `0x0000` (16-bit) `GAIN_TABLE_CTRL`
- `0x3982` = `0xac70` (16-bit) `PDC_DYN_EDGE_THRES`
- `0x3984` = `0xfa98` (16-bit) `PDC_DYN_LO_DEFECT_THRES`
- `0x3986` = `0xfc3f` (16-bit) `PDC_DYN_HI_DEFECT_THRES`
- `0x3988` = `0xac70` (16-bit) `PDC_DYN_EDGE_THRES_T2`
- `0x398a` = `0xfa98` (16-bit) `PDC_DYN_LO_DEFECT_THRES_T2`
- `0x398c` = `0xfc3f` (16-bit) `PDC_DYN_HI_DEFECT_THRES_T2`
- `0x3980` = `0x0003` (16-bit) `PIX_DEF_CORR`
- `0x3060` = `0xff01` (16-bit) `GAIN_TABLE_CTRL`
- `0x3340` = `0x0c60` (16-bit) `OTPM_CTRL`
- `0x3340` = `0x1c60` (16-bit) `OTPM_CTRL`
- `0x0101` = `0x01` (8-bit) `horizontal mirror`
- `0x0100` = `0x01` (8-bit) `MODE_SELECT`
- `0x44d6` = `0xb206` (16-bit) `DAC_LD_32_33`

17 rows are 8-bit and 723 rows are 16-bit.
