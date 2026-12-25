# gs23 registers

Register map for the Kaimou GS2.3 driver in this folder. It is the 1920×1200 list that streamed on a Raspberry Pi 5, CAM/DISP 0.

Kaimou:

- https://www.kaimou-semiconductor.com/
- https://www.kaimou-semiconductor.com/specification
- https://www.kaimou-semiconductor.com/kaimou-semiconductor/gs2.3-short-datasheet.pdf

Access is I2C address `0x30`. The register address is 16 bits. The value is 8 bits. The chip id is the pair at `0x3000` and `0x3001`: `0x20` then `0x21`, so `0x2021`. The revision at `0x3002` on this module is `0x01`.

A row whose address is `0xffff` is not a register. Its value is a delay in milliseconds. This list has two of those, each 1 ms.

## Picture

| Field | Value | Register |
| --- | --- | --- |
| Output | 1920×1200 | The array is 1928×1208. The image is the central 1920×1200 |
| Data format | RAW10 | `0x3018` bit 4 is 1. `0x5004` = `0x2b`, the MIPI RAW10 data type |
| Bayer | RGGB | Fourcc `pRAA` |
| Packed stride | 2400 bytes | 1920 × 10 / 8. `sizeimage` 2880000 |
| Lanes | 4 | `0x4e02` = `0x04`. `0x4e03` = `0x1f` enables lanes 0 to 3 |
| Line length | 2200 | `0x3112` = `0x08`, `0x3113` = `0x98` |
| Frame length | 2222 lines | `0x3110` = `0x08`, `0x3111` = `0xae`. This is 60 fps |
| Horizontal blank the driver reports | 280 | 2200 − 1920 |
| Vertical blank the driver reports | 1022 | 2222 − 1200 |
| Exposure | 594 lines | `0x3102` = `0x02`, `0x3103` = `0x52` |
| Analog gain | 1× | `0x3108` = `0x00`, `0x3109` = `0x00` |
| Digital gain | 1× | `0x4403` = `0x01`, `0x4404` = `0x00` |
| Link frequency | 405 MHz | Receiver log `Using a link rate of 810 Mbps` |
| Clock | 27 MHz | The crystal is on the module. GPIO 35 is not driven |

## Functions

### `0x3000` and `0x3001` chip id

`DEVICE_ID`. Read `0x3000` then `0x3001`. The driver accepts `0x2021` and rejects anything else. Probe prints `GS23 id 0x2021`.

`0x3002` is `REV_NUM`. This module reads `0x01`.

### `0x3006` reset and sleep

| Bit | Name | Function |
| --- | --- | --- |
| 0 | `RESET_SOFT` | 1 resets the sensor. 0 is normal operation |
| 1 | `PWDN_SOFT` | 1 is system sleep. MIPI stays in its normal state |
| 2 | `PWDN_ULPS` | 1 is system sleep with MIPI in ULPS |
| 3 | `RESET_FUNC_SOFT` | 1 resets the digital circuits other than MIPI and the registers |
| 4 | `RESET_MIPI_SOFT` | 1 resets MIPI |

The list writes `0x01` first, waits 1 ms, then writes `0x02`. Near the end it writes `0x00`, waits 1 ms, and then sets image enable. Stop does not use this register. Stop clears `0x300e`.

### `0x300e` image enable

| Bits | Name | Function |
| --- | --- | --- |
| 0 | `IMG_EN` | 1 starts the data stream in master exposure mode. 0 stops it |
| 1 | `EXP_MOD` | 0 is master exposure. 1 is slave exposure |
| 2 | `SLAVE_MOD` | 0 is continuous frame-sync trigger. 1 is a single trigger |
| 4:3 | `FSYNC_MOD` | In continuous trigger mode, 0 triggers exposure on the active edge, 1 triggers readout, and 3 uses the pulse width as the exposure |

The streamed value is `0x01`: master exposure, image enable set, frame sync not used. The 22-pin connector has no frame-sync wire. The FPC has two solder pads, trigger and sync. Standby writes `0x00`. The overlay parameter `trigger` starts slave mode instead, and the wiring is in [TRIGGER.md](TRIGGER.md). The fields below are the rest of the sync and trigger block. The streamed list does not write them, so they stay at the reset values.

### Sync and trigger

Kaimou describes two ways to run the sensor. Master mode is free running: exposure and readout follow the programmed line length and frame length, and FSYNC is an output. Slave mode takes an external FSYNC. In slave mode FSYNC is an input, and a pulse on that pin still starts the data stream when `IMG_EN` is clear. EFSYNC is a second external frame-sync input. A slave pulse has to be wider than 10 XVCLK cycles. In pulse-width exposure the pulse also has to last at least one line time.

In master mode an exposure or gain written during frame N takes effect in frame N+2.

| Mode | `EXP_MOD` | `SLAVE_MOD` | `FSYNC_MOD` | What the pin does |
| --- | --- | --- | --- | --- |
| Master, free running | 0 | 0 | 0 | FSYNC is an output. Frames follow `HTS` and `VTS`. The streamed byte `0x01` is this mode with `IMG_EN` set |
| Continuous trigger | 1 | 0 | 0 | Each active FSYNC edge starts an exposure. The frame rate follows the pulse rate. With no pulse the sensor waits |
| Readout trigger | 1 | 0 | 1 | The active FSYNC edge starts readout |
| Pulse-width exposure | 1 | 0 | 3 | Exposure time equals the FSYNC pulse width |
| Single trigger | 1 | 1 | 0 | One FSYNC pulse synchronizes the sensor. After that pulse it continues on the programmed frame timing |

`FSYNC_MOD` applies in continuous trigger mode. The register list defines values 0, 1, and 3.

#### `0x300c` pad polarity

Reset value `0x1d`.

| Bit | Name | Function |
| --- | --- | --- |
| 2 | `FSYNC_SEL` | FSYNC edge. 0 is falling. 1 is rising. The reset value selects rising |
| 3 | `EFSYNC_SEL` | EFSYNC edge. 0 is falling. 1 is rising. The reset value selects rising |
| 4 | strobe pad | Strobe-pad edge. 0 is falling. 1 is rising. The reset value selects rising |
| 0 | `EN_PWDN` | 1 makes the sensor follow the external power-down pin |
| 1 | `PWDN_SEL` | 0 is active-low power down. 1 is active high |
| 5 | `IIC_SLAVE_ID_SEL` | 0 answers the default I2C address. 1 answers the address selected by the address strap |

#### `0x3011` to `0x3014` frame-sync delay

`FSYNC_DELAY` is a 32-bit count of XVCLK cycles, with the high byte at `0x3011` and the low byte at `0x3014`. XVCLK is the 24 MHz or 27 MHz reference. The register list gives a range of 0 to 178 seconds. The reset value is 0.

#### `0x3015` and `0x3016` frame-sync start point

`FSYNC_ST_PNT` is 16 bits, high byte at `0x3015` and low byte at `0x3016`. The reset value is 0. The register list does not give a unit for this field.

#### `0x3021` software trigger

Bit 0 is `FSYNC_SOFT`, write-1-to-trigger. Writing 1 fires one image capture while the sensor is in slave exposure mode. The bit clears itself. The streamed list writes `0xc0` and later `0x0c`. Bit 0 stays 0 in both of those bytes, so the software trigger is not used. Bit 2 of `0x0c` is `SR_ST`, the trigger that copies analog registers. Bit 3 is `DC_SR_ST`.

#### `0x3024` trigger flag

Bit 1 is `FSYNC_FLAG`, read only. 0 is idle. 1 means a slave-mode trigger is active. Bit 0 is `IMG_STOP_STATUS`, and it reads 1 when the stream has stopped.

#### `0x3029` to `0x302b` frame-sync debounce

`FSYNC_WAIT_CNT` is the debounce time for a pad FSYNC. Bits 18:16 are `0x3029` bits 2:0, bits 15:8 are `0x302a`, and bits 7:0 are `0x302b`. The reset value is 10.

#### `0x302c` to `0x302e` frame-sync output

These apply when FSYNC is the master-mode output.

| Register | Name | Reset | Function |
| --- | --- | --- | --- |
| `0x302c` bit 0 | `FSYNC_OUT_POL` | 1 | Output polarity |
| `0x302d` | `FSYNC_OUT_LEN` high | `0x00` | Output pulse width, high byte |
| `0x302e` | `FSYNC_OUT_LEN` low | `0x01` | Output pulse width, low byte. The reset width is 1 |

#### `0x3127` to `0x312f` strobe

`STROBE_EN` is the flash-illumination output. The reset value of `0x3127` is `0x30`, which leaves the strobe off, in automatic mode, active high.

| Bits of `0x3127` | Name | Function |
| --- | --- | --- |
| 0 | `STROBE_EN` | 1 enables the strobe output |
| 2:1 | `STROBE_MOD` | 0 automatic, 1 manual, 2 register pass-through |
| 3 | `STROBE_ST_MOD` | Start-point direction. 0 is earlier than the last-row exposure. 1 is later |
| 4 | `STROBE_END_MOD` | End-point direction. 0 is earlier than the last-row exposure. 1 is later. The reset value is 1 |
| 5 | `STROBE_POL` | 1 is active high. 0 is active low. The reset value is 1 |

In manual mode the start point is `STROBE_ST_PNT` at `0x3128` and `0x3129`, and the end point is `STROBE_END_PNT` at `0x312a` and `0x312b`. Both reset to `0xffff`. `STROBE_ST_SYNC_ROW` at `0x312c` bits 3:0 and `0x312d` is how many lines the start point moves. `STROBE_END_SYNC_ROW` at `0x312e` bits 3:0 and `0x312f` is the same count for the end point. Both reset to 0.

#### `0x3125` long exposure

Bit 0 is `GRE_VTS_EN`. 1 makes the frame length grow when the exposure is longer than `VTS`. The reset value is 0, so the frame length stays at the programmed value. Bits 7:1 are `GRE_VTS_GAP`, the gap in lines between the end of the frame and the exposure during that extension. The reset value of the byte is `0x24`, so the gap is 18 lines.

### `0x3007` mirror

Bit 0 is horizontal mirror. Bit 1 is vertical mirror. The streamed list does not write `0x3007`, so both stay at the reset value 0.

### `0x3017` binning and skipping

Bits 1:0 are horizontal binning, 3:2 vertical binning, 5:4 horizontal skipping, 7:6 vertical skipping. The list writes `0x00`, so the 1920×1200 window is not binned.

### `0x3018` ADC width

Bit 4, `AD_BIT`, is 0 for 9-bit and 1 for 10-bit. The list writes `0x10`, so the converter is 10-bit. Bit 0, `DARK_OUT_EN`, is 0, so the dark rows are not part of the output.

### `0x3100` image-register lock

Bit 0 is `IMG_REG_LOCK`. 0 unlocks the exposure, gain, and frame-size registers. 1 locks them. The list writes `0x00` before it changes exposure and gain. A later exposure or gain write has to find this bit clear, or the write does not take.

### `0x3102` and `0x3103` exposure

`EXP` is the coarse exposure in lines. `0x3102` is the high byte and `0x3103` is the low byte. The step is one line. The list's early write is `0x0001`. The write that is in effect at stream on is `0x0252`, 594 lines.

Frame length at stream on is 2222 lines, 60 fps. The maximum exposure is frame length minus 50 lines.

### `0x3108` and `0x3109` analog gain

`ADC_GAIN` is 10 bits. `0x3108` bits 1:0 are the top two bits. `0x3109` is the low byte. The code is `1024 - 1024 / gain`. A code of 0 is 1×. A code of `0x300` is 4×. A code of `0x380` is 8×. The value at stream on is `0x0000`, 1×.

Kaimou lists analog gain from 1× to 8× on the [specification](https://www.kaimou-semiconductor.com/specification). The same page gives read noise at 16×.

### `0x4403` and `0x4404` digital gain

`DG_GLOBAL` is an unsigned 6.8 number. 256, written `0x4403` = `0x01` and `0x4404` = `0x00`, is 1×. The register list gives a resolution of 1/256. The streamed list leaves this pair at 1×.

### `0x3110` to `0x3113` frame size

`VTS` at `0x3110` and `0x3111` is the frame height in lines, `0x08ae` = 2222 at stream on. `HTS` at `0x3112` and `0x3113` is the line length in pixel clocks, `0x0898` = 2200. Vertical blank is `VTS` minus 1200. Horizontal blank is `HTS` minus 1920. Raising `VTS` lowers the frame rate: 13333 lines is 10 fps, 6667 is 20 fps, 4444 is 30 fps, and 2222 is 60 fps.

The active window inside that frame is `VTS_ST` / `VTS_END` at `0x3114` to `0x3117` and `HTS_ST` / `HTS_END` at `0x3118` to `0x311b`. The list writes vertical `0x0004` to `0x04b3` and horizontal `0x0004` to `0x0783`.

### `0x4e02` and `0x4e03` lanes

`LVDS_TX_ENCODER_LANES` is the lane count. The list writes `0x04`. The legal counts in the register list are 1, 2, and 4. `0x4e03` bit 4 is the serializer bit order, 1 for MSB first. Bits 3:0 enable the physical lanes. `0x1f` enables lanes 0 to 3. The overlay lane list is `1 2 3 4`.

### `0x5004` MIPI data type

Bits 5:0 are `SCG_CH_DT`, the MIPI data identifier. The list writes `0x2b`, RAW10. The packed fourcc on the Pi receiver is `pRAA`.

### `0x4602` automatic exposure

Bit 0 is `AEC_EN`. The list writes `0x02` and later `0x00`. The value at stream on is `0x00`, so automatic exposure is off and the line count in `0x3102` / `0x3103` is the exposure.

### PLL

The clock block is the `0x3300` page. The list was written for a 27 MHz input. The module crystal is that input. Do not drive GPIO 35. The link the driver programs is 405 MHz. The receiver logged `Using a link rate of 810 Mbps`. The pixel rate the driver reports is 293333333, which is line length 2200 times frame length 2222 times 60 frames a second.

| Address | Value | Name |
| --- | --- | --- |
| `0x3304` | `0xdc` | `PLL1_FBDIV` |
| `0x3302` | `0x41` | `PLL1_REFDIV` and bias trim |
| `0x3306` | `0x09` | `PLL1_DIV_MODE` |
| `0x3305` | `0x65` | pixel, ADC, and ADC-clock dividers |
| `0x3309` | `0xb4` | `PLL2_FBDIV` |
| `0x3307` | `0x41` | `PLL2_REFDIV` and bias trim |
| `0x330a` | `0x1b` | `PLL2` bit clock and byte clock |
| `0x330b` | `0x01` | `PLL2_BITCLK_EN` |

### `0x3c39` lane map

The list writes `0x0f`. That is the MIPI lane select for this 4-lane mode, together with `0x4e02` and `0x4e03`.

### `0x3602` to `0x36d4` analog timing

The row at `0x3602` opens the analog timing block. The following `0x36` page is that block. Those rows are written in order and are not decoded bit by bit.

### Black level, clamp, and correction

`0x4102`, `0x4103`, `0x4203`, and `0x4502` are the black-level and defective-pixel rows. The last `0x4102` is `0x1b`. The last `0x4203` is `0x2b`. `0x4502` bits are `DPC_EN` bit 0, `PEDESTAL_EN` bit 1, `DPC_BYPASS_EN` bit 2, and `DPC_MOD` bit 3. The list writes `0x04`, so bypass is set and the correction is off. `0x01` turns the correction on, and that mode mixes neighbouring Bayer colours. `0x4103` = `0x00`. These rows stay in the order written. Duplicate addresses are later revisions.

### `0x4a00` tone curve

The `0x4a` page is the on-sensor tone curve. Bit 0 of `0x4a00` is the page lock. 1 is locked. 0 unlocks the page. The driver writes `0x4a00=0x00` and then `0x4a02=0x01` before stream on. `0x4a02=0x01` turns the curve on. `0x4a02=0x00` leaves the raw frame linear.

The curve is 30 big-endian 16-bit points starting at `0x4a05`. The loaded points are 73, 135, 189, 233, 263, 291, 308, 325, 355, 377, 398, 419, 430, 447, 475, 499, 535, 550, 580, 614, 650, 674, 702, 731, 787, 826, 863, 897, 963, 1023. With the curve on, a linear black of about 64 DN comes out near 246 DN. The PiSP tuning file uses black level 15744 for that lifted pedestal.

## Write order

424 rows, in the order the driver writes them. A delay row has no register.

- `0x3006` = `0x01` `RESET_MIPI_SOFT, RESET_FUNC_SOFT, PWDN_ULPS, PWDN_SOFT, RESET_SOFT`
- delay `1` ms
- `0x3006` = `0x02` `RESET_MIPI_SOFT, RESET_FUNC_SOFT, PWDN_ULPS, PWDN_SOFT, RESET_SOFT`
- `0x300a` = `0x00` `SC_REG_LOCK`
- `0x3300` = `0x00` `PLL_REG_LOCK`
- `0x3100` = `0x00` `IMG_REG_LOCK`
- `0x3101` = `0x00` `IMG_LOCK_ERR`
- `0x3600` = `0x00` `register unlock`
- `0x3c00` = `0x00` `MIPI_REG_LOCK`
- `0x4f00` = `0x00` `register unlock`
- `0x3200` = `0x00` `IO_REG_LOCK`
- `0x4c00` = `0x00` `register unlock`
- `0x5000` = `0x00` `SCG_REG_LOCK`
- `0x3500` = `0x00` `TS_REG_LOCK`
- `0x3800` = `0x00` `register unlock`
- `0x4100` = `0x00` `BLC_REG_LOCK`
- `0x4200` = `0x00` `DBLC_REG_LOCK`
- `0x4500` = `0x00` `DPC_REG_LOCK`
- `0x4600` = `0x00` `register unlock`
- `0x3100` = `0x00` `IMG_REG_LOCK`
- `0x4300` = `0x00` `register unlock`
- `0x3110` = `0x08` `VTS`
- `0x3111` = `0xae` `VTS`
- `0x3112` = `0x08` `HTS`
- `0x3113` = `0x98` `HTS`
- `0x3114` = `0x00` `VTS_ST`
- `0x3115` = `0x04` `VTS_ST`
- `0x3116` = `0x04` `VTS_END`
- `0x3117` = `0xb3` `VTS_END`
- `0x3118` = `0x00` `HTS_ST`
- `0x3119` = `0x04` `HTS_ST`
- `0x311a` = `0x07` `HTS_END`
- `0x311b` = `0x83` `HTS_END`
- `0x303a` = `0x3a` `DVPCLK_GATE_EN, DATA_MOD, DOUT_MOD`
- `0x4d02` = `0x3c` `FORMAT_BT656_EN`
- `0x3206` = `0x00` `OE_D7~OE_D0`
- `0x3207` = `0x00` `OE_D9~OE_D8，OE_PCLK`
- `0x3208` = `0x96` `PU_HSYNC`
- `0x320e` = `0x70` `[3:0]：IO_MUX_HSYNC[3:0]；[7:4]：IO_MUX_VSYNC[3:0]`
- `0x3017` = `0x00` `SKIPPING_V, SKIPPING_H, BINNING_V, BINNING_H`
- `0x3018` = `0x12` `AD_BIT, DARK_OUT_EN`
- `0x5004` = `0x2b` `SCG_CH_DT`
- `0x3c39` = `0x0f` `MIPI lane select`
- `0x3c02` = `0x00` `MIPI_CLK_PERIOD`
- `0x3c03` = `0x09` `MIPI_CLK_PERIOD`
- `0x4e02` = `0x04` `LVDS_TX_ENCODER_LANES`
- `0x4e03` = `0x1f` `LVDS_TX_DATA_SWAP, LVDS_TX_LANE_EN`
- `0x4e05` = `0x07` `LVDS_TX_PACKET_LEN`
- `0x4e06` = `0xa8` `LVDS_TX_PACKET_LEN`
- `0x3177` = `0x12` `TEST1_CTRL_FALL[15:8]`
- `0x3178` = `0xb1` `TEST1_CTRL_FALL[7:0]`
- `0x301c` = `0x20` `PD_DC_BP, PD_VRSF_BP, PD_LVDS_BP, PD_CPN2_BP, PD_LDO_BP, PD_REF_PLL_BP, PD_RDEC_BP`
- `0x3830` = `0x01` `PD_VRSF`
- `0x301a` = `0x00` `PD_DT_BP, PD_CC_BP, PD_CLP_BP, PD_PC_BP, PD_CPP_BP, PD_CPN_BP, PD_TS_BP, PD_REF_BP`
- `0x3304` = `0xdc` `PLL1_FBDIV`
- `0x3302` = `0x41` `PLL1_REFDIV, PLL1_TEST_FREF, PLL1_TEST_FDIV, PLL1_ICP_SEL, PLL1_BIAS_TRIM`
- `0x3306` = `0x09` `PLL1_TEST_SEL, PLL1_BYPASS, PLL1_DIV_MODE, PLL1_OUTDIV_EN`
- `0x3305` = `0x79` `PLL1_DIV_ADC, PLL1_DIV_ACLKN, PLL1_DIV_PCLK`
- `0x3305` = `0x61` `PLL1_DIV_ADC, PLL1_DIV_ACLKN, PLL1_DIV_PCLK`
- `0x3305` = `0x65` `PLL1_DIV_ADC, PLL1_DIV_ACLKN, PLL1_DIV_PCLK`
- `0x330e` = `0x10` `DIV_I2CLK`
- `0x330c` = `0x1b` `PLL1_DIV_SRCLK`
- `0x3309` = `0xb4` `PLL2_FBDIV`
- `0x3307` = `0x41` `PLL2_REFDIV, PLL2_TEST_FREF, PLL2_TEST_FDIV, PLL2_ICP_SEL, PLL2_BIAS_TRIM`
- `0x330a` = `0x3b` `PLL2_DIV_BYTECLK, PLL2_DIV_BITCLK, PLL2_OUTDIV_EN, PLL2_BYPASS, PLL2_DIV_MODE`
- `0x330a` = `0x1b` `PLL2_DIV_BYTECLK, PLL2_DIV_BITCLK, PLL2_OUTDIV_EN, PLL2_BYPASS, PLL2_DIV_MODE`
- `0x330a` = `0x1b` `PLL2_DIV_BYTECLK, PLL2_DIV_BITCLK, PLL2_OUTDIV_EN, PLL2_BYPASS, PLL2_DIV_MODE`
- `0x330b` = `0x01` `PLL2_DIV_DVPCLK, PLL2_BITCLK_EN`
- `0x3312` = `0x6c` `PER_NUM`
- `0x3314` = `0x00` `TSCLK_EXP_NUM[11:8]`
- `0x3315` = `0x24` `TSCLK_EXP_NUM[7:0]`
- `0x3316` = `0x00` `SRCLK_EXP_NUM[11:8]`
- `0x3317` = `0x04` `SRCLK_EXP_NUM[7:0]`
- `0x3318` = `0x00` `I2CLK_UG_EXP_NUM[11:8]`
- `0x3319` = `0x53` `I2CLK_UG_EXP_NUM[7:0]`
- `0x331a` = `0x02` `SCLK_EXP_NUM[11:8]`
- `0x331b` = `0x94` `SCLK_EXP_NUM[7:0]`
- `0x331c` = `0x02` `DTCLK_EXP_NUM[11:8]`
- `0x331d` = `0x94` `DTCLK_EXP_NUM[7:0]`
- `0x331e` = `0x05` `ACLK_EXP_NUM[13:8]`
- `0x331f` = `0x28` `ACLK_EXP_NUM[7:0]`
- `0x3320` = `0x02` `ACLKDIVN_EXP_NUM[11:8]`
- `0x3321` = `0x94` `ACLKDIVN_EXP_NUM[7:0]`
- `0x3322` = `0x02` `OCLK_EXP_NUM[11:8]`
- `0x3323` = `0x88` `OCLK_EXP_NUM[7:0]`
- `0x3324` = `0x02` `TCLK_EXP_NUM[11:8]`
- `0x3325` = `0x88` `TCLK_EXP_NUM[7:0]`
- `0x3326` = `0x05` `DVPCLK_EXP_NUM[11:8]`
- `0x3327` = `0x10` `DVPCLK_EXP_NUM[7:0]`
- `0x3328` = `0x0c` `BITCLK_EXP_NUM[13:8]`
- `0x3329` = `0xa8` `BITCLK_EXP_NUM[7:0]`
- `0x332a` = `0x01` `BYTECLK_EXP_NUM[11:8]`
- `0x332b` = `0x95` `BYTECLK_EXP_NUM[7:0]`
- `0x4125` = `0x00` `BLC_AFD_DPTC`
- `0x4126` = `0x51` `BLC_AFD_DPTC`
- `0x4127` = `0x00` `BLC_AFD_DPTC`
- `0x316b` = `0x00` `RX on`
- `0x3808` = `0x01` `cm cascode off, vssw off`
- `0x381a` = `0x00`
- `0x381b` = `0x9f`
- `0x4603` = `0x50`
- `0x4106` = `0x01` `BLC_AFB_MIN`
- `0x4107` = `0x00` `BLC_AFB_MIN`
- `0x3702` = `0x1b`
- `0x3703` = `0x1b`
- `0x36cc` = `0x00` `analog timing`
- `0x36cd` = `0x70` `analog timing`
- `0x380e` = `0x25`
- `0x380b` = `0x30`
- `0x380c` = `0x25`
- `0x3829` = `0x04`
- `0x382a` = `0x00`
- `0x3802` = `0x00` `PD_ADCCNT.PD_PC`
- `0x3803` = `0x00`
- `0x370a` = `0x0c` `enable the external clamp`
- `0x370b` = `0x00`
- `0x3700` = `0x00` `unlock`
- `0x5c5a` = `0x06` `BLCOS_GAIN`
- `0x4403` = `0x01` `DG_GLOBAL`
- `0x4404` = `0x00` `DG_GLOBAL`
- `0x3809` = `0x74` `pixel-clock drive strength`
- `0x380a` = `0x08` `pixel-clock drive strength`
- `0x3816` = `0x9e`
- `0x3817` = `0x01`
- `0x3814` = `0x54`
- `0x3815` = `0x83`
- `0x3022` = `0x28` `MIPI_CL_STATUS, MIPI_DL_STATUS, MIPI_ESCAPE_STATUS, MIPI_STOP_STATUS`
- `0x380f` = `0x13`
- `0x3810` = `0x09`
- `0x316f` = `0x03`
- `0x3170` = `0x6a`
- `0x410a` = `0x03` `BLC_AVE_ROW_SEL`
- `0x410b` = `0xfc` `BLC_AVE_ROW_SEL`
- `0x4102` = `0x1b` `BLC_AFB_TIMING, BLC_STAT_EN, BLC_ADJ_MOD, BLC_FILTER, BLC_EN`
- `0x4203` = `0x2b` `DBLC_DITHER_EN, DBLC_AVE_ROW_NUM, DBLC_FRAME_VALID, DBLC_STAT_EN, DBLC_MOD, DBLC_FILTER, DBLC_EN`
- `0x4502` = `0x04` `DPC_MOD, DPC_BYPASS_EN, PEDESTAL_EN, DPC_EN`
- `0x4602` = `0x00` `AEC_EN`
- `0x4103` = `0x00` `BLC_AFB_MAX`
- `0x3806` = `0x63`
- `0x3602` = `0x00` `analog timing`
- `0x3603` = `0x01` `analog timing`
- `0x3604` = `0x00` `analog timing`
- `0x3605` = `0x11` `analog timing`
- `0x3606` = `0x00` `analog timing`
- `0x3607` = `0x00` `analog timing`
- `0x3608` = `0x03` `analog timing`
- `0x3609` = `0xc7` `analog timing`
- `0x360a` = `0x01` `analog timing`
- `0x360b` = `0xb2` `analog timing`
- `0x360c` = `0x02` `analog timing`
- `0x360d` = `0x15` `analog timing`
- `0x360e` = `0x00` `analog timing`
- `0x360f` = `0x01` `analog timing`
- `0x3610` = `0x03` `analog timing`
- `0x3611` = `0xc7` `analog timing`
- `0x3612` = `0x00` `analog timing`
- `0x3613` = `0x01` `analog timing`
- `0x3614` = `0x03` `analog timing`
- `0x3615` = `0xc7` `analog timing`
- `0x3616` = `0x00` `analog timing`
- `0x3617` = `0x11` `analog timing`
- `0x3618` = `0x03` `analog timing`
- `0x3619` = `0xb6` `analog timing`
- `0x361a` = `0x00` `analog timing`
- `0x361b` = `0xb6` `analog timing`
- `0x361c` = `0x03` `analog timing`
- `0x361d` = `0x95` `analog timing`
- `0x361e` = `0x00` `analog timing`
- `0x361f` = `0x21` `analog timing`
- `0x3620` = `0x00` `analog timing`
- `0x3621` = `0xb6` `analog timing`
- `0x3622` = `0x00` `analog timing`
- `0x3623` = `0x21` `analog timing`
- `0x3624` = `0x00` `analog timing`
- `0x3625` = `0xae` `analog timing`
- `0x3626` = `0x01` `analog timing`
- `0x3627` = `0xb2` `analog timing`
- `0x3628` = `0x02` `analog timing`
- `0x3629` = `0x04` `analog timing`
- `0x362a` = `0x1f` `analog timing`
- `0x362b` = `0xff` `analog timing`
- `0x362c` = `0x1f` `analog timing`
- `0x362d` = `0xff` `analog timing`
- `0x362e` = `0x00` `analog timing`
- `0x362f` = `0x09` `analog timing`
- `0x3630` = `0x00` `analog timing`
- `0x3631` = `0xdf` `analog timing`
- `0x3632` = `0x00` `analog timing`
- `0x3633` = `0xdf` `analog timing`
- `0x3634` = `0x00` `analog timing`
- `0x3635` = `0xf0` `analog timing`
- `0x3636` = `0x01` `analog timing`
- `0x3637` = `0xb2` `analog timing`
- `0x3638` = `0x01` `analog timing`
- `0x3639` = `0xc2` `analog timing`
- `0x363a` = `0x01` `analog timing`
- `0x363b` = `0x21` `analog timing`
- `0x363c` = `0x01` `analog timing`
- `0x363d` = `0xa1` `analog timing`
- `0x363e` = `0x02` `analog timing`
- `0x363f` = `0x36` `analog timing`
- `0x3640` = `0x03` `analog timing`
- `0x3641` = `0xb6` `analog timing`
- `0x3642` = `0x03` `analog timing`
- `0x3643` = `0xbf` `analog timing`
- `0x3644` = `0x03` `analog timing`
- `0x3645` = `0xc7` `analog timing`
- `0x3646` = `0x03` `analog timing`
- `0x3647` = `0xbf` `analog timing`
- `0x3648` = `0x03` `analog timing`
- `0x3649` = `0xc7` `analog timing`
- `0x364a` = `0x00` `analog timing`
- `0x364b` = `0x32` `analog timing`
- `0x364c` = `0x00` `analog timing`
- `0x364d` = `0xa5` `analog timing`
- `0x364e` = `0x00` `analog timing`
- `0x364f` = `0x32` `analog timing`
- `0x3650` = `0x00` `analog timing`
- `0x3651` = `0xa5` `analog timing`
- `0x3652` = `0x00` `analog timing`
- `0x3653` = `0x21` `analog timing`
- `0x3654` = `0x00` `analog timing`
- `0x3655` = `0x32` `analog timing`
- `0x3656` = `0x00` `analog timing`
- `0x3657` = `0x21` `analog timing`
- `0x3658` = `0x00` `analog timing`
- `0x3659` = `0xb6` `analog timing`
- `0x365a` = `0x01` `analog timing`
- `0x365b` = `0x11` `analog timing`
- `0x365c` = `0x01` `analog timing`
- `0x365d` = `0xb2` `analog timing`
- `0x365e` = `0x02` `analog timing`
- `0x365f` = `0x25` `analog timing`
- `0x3660` = `0x03` `analog timing`
- `0x3661` = `0xc7` `analog timing`
- `0x3662` = `0x02` `analog timing`
- `0x3663` = `0x76` `analog timing`
- `0x3664` = `0x03` `analog timing`
- `0x3665` = `0xc7` `analog timing`
- `0x3666` = `0x1f` `analog timing`
- `0x3667` = `0xff` `analog timing`
- `0x3668` = `0x1f` `analog timing`
- `0x3669` = `0xff` `analog timing`
- `0x366a` = `0x00` `analog timing`
- `0x366b` = `0x21` `analog timing`
- `0x366e` = `0x00` `analog timing`
- `0x366f` = `0x00` `analog timing`
- `0x3670` = `0x01` `analog timing`
- `0x3671` = `0x21` `analog timing`
- `0x3672` = `0x00` `analog timing`
- `0x3673` = `0x2a` `analog timing`
- `0x3674` = `0x01` `analog timing`
- `0x3675` = `0x21` `analog timing`
- `0x3676` = `0x01` `analog timing`
- `0x3677` = `0xb2` `analog timing`
- `0x3678` = `0x02` `analog timing`
- `0x3679` = `0x36` `analog timing`
- `0x367a` = `0x00` `analog timing`
- `0x367b` = `0x09` `analog timing`
- `0x367c` = `0x01` `analog timing`
- `0x367d` = `0xb2` `analog timing`
- `0x367e` = `0x00` `analog timing`
- `0x367f` = `0xcf` `analog timing`
- `0x3682` = `0x01` `analog timing`
- `0x3683` = `0xe3` `analog timing`
- `0x3686` = `0x01` `analog timing`
- `0x3687` = `0x11` `analog timing`
- `0x3688` = `0x01` `analog timing`
- `0x3689` = `0x80` `analog timing`
- `0x368a` = `0x02` `analog timing`
- `0x368b` = `0x25` `analog timing`
- `0x368e` = `0x00` `analog timing`
- `0x368f` = `0x32` `analog timing`
- `0x3690` = `0x00` `analog timing`
- `0x3691` = `0xa5` `analog timing`
- `0x3692` = `0x00` `analog timing`
- `0x3693` = `0x32` `analog timing`
- `0x3694` = `0x00` `analog timing`
- `0x3695` = `0xa5` `analog timing`
- `0x3696` = `0x00` `analog timing`
- `0x3697` = `0x00` `analog timing`
- `0x3698` = `0x00` `analog timing`
- `0x3699` = `0xb6` `analog timing`
- `0x369a` = `0x00` `analog timing`
- `0x369b` = `0x00` `analog timing`
- `0x369c` = `0x00` `analog timing`
- `0x369d` = `0xb6` `analog timing`
- `0x369e` = `0x01` `analog timing`
- `0x369f` = `0xd3` `analog timing`
- `0x36a0` = `0x02` `analog timing`
- `0x36a1` = `0x15` `analog timing`
- `0x36a2` = `0x00` `analog timing`
- `0x36a3` = `0x11` `analog timing`
- `0x36a4` = `0x01` `analog timing`
- `0x36a5` = `0xe3` `analog timing`
- `0x36a6` = `0x01` `analog timing`
- `0x36a7` = `0x9f` `analog timing`
- `0x36a8` = `0x02` `analog timing`
- `0x36a9` = `0x04` `analog timing`
- `0x36aa` = `0x01` `analog timing`
- `0x36ab` = `0x9f` `analog timing`
- `0x36ac` = `0x02` `analog timing`
- `0x36ad` = `0x04` `analog timing`
- `0x36ae` = `0x01` `analog timing`
- `0x36af` = `0x8d` `extend the 1x sunspot-counter range`
- `0x36b0` = `0x01` `WR_SB 1X`
- `0x36b1` = `0x91` `analog timing`
- `0x36b2` = `0x01` `analog timing`
- `0x36b3` = `0x8d` `analog timing`
- `0x36b4` = `0x01` `analog timing`
- `0x36b5` = `0x96` `analog timing`
- `0x36b6` = `0x01` `analog timing`
- `0x36b7` = `0x8d` `analog timing`
- `0x36b8` = `0x01` `analog timing`
- `0x36b9` = `0x9b` `analog timing`
- `0x36ba` = `0x01` `analog timing`
- `0x36bb` = `0x8d` `analog timing`
- `0x36bc` = `0x01` `analog timing`
- `0x36bd` = `0xa0` `analog timing`
- `0x36be` = `0x00` `analog timing`
- `0x36bf` = `0x00` `analog timing`
- `0x36c0` = `0x01` `analog timing`
- `0x36c1` = `0xb2` `analog timing`
- `0x36c4` = `0x00` `analog timing`
- `0x36c5` = `0xbe` `analog timing`
- `0x36c6` = `0x03` `analog timing`
- `0x36c7` = `0xcf` `analog timing`
- `0x36c8` = `0x01` `analog timing`
- `0x36c9` = `0x00` `analog timing`
- `0x36ca` = `0x03` `analog timing`
- `0x36cb` = `0xd7` `analog timing`
- `0x36c2` = `0x03` `analog timing`
- `0x36c3` = `0xe0` `analog timing`
- `0x36d5` = `0x00` `analog timing`
- `0x36d6` = `0x00` `analog timing`
- `0x36d7` = `0x01` `analog timing`
- `0x36d8` = `0xb2` `analog timing`
- `0x36d9` = `0x01` `analog timing`
- `0x36da` = `0xa1` `analog timing`
- `0x36db` = `0x03` `analog timing`
- `0x36dc` = `0xc7` `analog timing`
- `0x36d2` = `0x01` `analog timing`
- `0x36d4` = `0x01` `analog timing`
- `0x5d00` = `0x07` `BLC_K1_0`
- `0x5d01` = `0x40` `PSC_K_0`
- `0x5d02` = `0x05` `RDN_ADDBACK_STR_0`
- `0x5d03` = `0x40` `RDN_ADDBACK_MIN_0`
- `0x5d04` = `0x80` `SP_W_EDGE_0`
- `0x5d05` = `0x80` `SP_B_EDGE_0`
- `0x5d06` = `0xff` `SP_ABS_VAL_0`
- `0x5d07` = `0x80` `SP_LUT_K1_0`
- `0x5d08` = `0x04` `SP_LUT_K2_0`
- `0x5d09` = `0x00` `RDN_SLOP_OFFSET_LUT_0`
- `0x5d0a` = `0x0d` `DPC_FLAT_TH_0`
- `0x5d0b` = `0x00` `GM_DC_0`
- `0x5d0c` = `0x08` `SERIAL_0_0,OFFSET`
- `0x5d0d` = `0x00` `SERIAL_0_1`
- `0x5d0e` = `0x00` `SERIAL_0_2`
- `0x5d0f` = `0x00` `SERIAL_0_3`
- `0x5d10` = `0x01` `SERIAL_0_4`
- `0x5d11` = `0x00` `SERIAL_0_5`
- `0x5d12` = `0x00` `SERIAL_0_6`
- `0x5d13` = `0x00` `SERIAL_0_7`
- `0x4c02` = `0x01` `SCALER_BYPASS`
- `0x4c03` = `0x00` `SCALER_MODE`
- `0x4f3b` = `0x00` `OFIFO_VTS_ST[10:8]`
- `0x4f3c` = `0x04` `OFIFO_VTS_ST[7:0]`
- `0x4f3d` = `0x04` `OFIFO_VTS_END[10:8]`
- `0x4f3e` = `0xb3` `OFIFO_VTS_END[7:0]`
- `0x4f3f` = `0x00` `OFIFO_HTS_ST[10:8]`
- `0x4f40` = `0x04` `OFIFO_HTS_ST[7:0]`
- `0x4f41` = `0x07` `OFIFO_HTS_END[10:8]`
- `0x4f42` = `0x83` `OFIFO_HTS_END[7:0]`
- `0x350a` = `0x01` `TS_ACTIVE_START[21:16]`
- `0x350b` = `0x1d` `TS_ACTIVE_START[15:8]`
- `0x350c` = `0x78` `TS_ACTIVE_START[7:0]`
- `0x368c` = `0x03` `analog timing`
- `0x368d` = `0xb0` `EN_CM_END stays shorter than EN_RMP_END`
- `0x3680` = `0x01` `analog timing`
- `0x3681` = `0x10` `analog timing`
- `0x3684` = `0x02` `analog timing`
- `0x3685` = `0x20` `analog timing`
- `0x366c` = `0x01` `ECLP_ACT`
- `0x366d` = `0x00` `ECLP_ACT`
- `0x3706` = `0x00` `enable the 1x to 4x sunspot counter`
- `0x3707` = `0x00`
- `0x3708` = `0x00` `millercapmax@16x`
- `0x3709` = `0x00`
- `0x3717` = `0x03` `clp/eclpvoltage`
- `0x3718` = `0x1a` `external-clamp voltage`
- `0x314d` = `0x00` `SH_RX_ST[11:8]`
- `0x314e` = `0x87` `SH_RX_ST[7:0]`
- `0x314f` = `0x00` `SH_RX_END[11:8]`
- `0x3150` = `0x53` `SH_RX_END[7:0]`
- `0x3151` = `0x01` `SH_TX_ST[11:8]`
- `0x3152` = `0x2c` `SH_TX_ST[7:0]`
- `0x3153` = `0x00` `SH_TX_END[11:8]`
- `0x3154` = `0xf8` `SH_TX_END[7:0]`
- `0x3157` = `0x00` `FOT_VBN_ST[16:8]`
- `0x3158` = `0xa5` `FOT_VBN_ST[7:0]`
- `0x3159` = `0x07` `FOT_VBN_END[15:8]`
- `0x315a` = `0x17` `FOT_VBN_END[7:0]`
- `0x315b` = `0x0a` `FOT_DS2_ST[15:8]`
- `0x315c` = `0x50` `FOT_DS2_ST[7:0]`
- `0x315d` = `0x2a` `FOT_DS2_END[15:8]`
- `0x315e` = `0x8a` `FOT_DS2_END[7:0]`
- `0x315f` = `0x0e` `FOT_RX_FALL[15:8]`
- `0x3160` = `0x68` `FOT_RX_FALL[7:0]`
- `0x3161` = `0x37` `FOT_TX_ST[15:8]`
- `0x3162` = `0x6e` `FOT_TX_ST[7:0]`
- `0x3163` = `0x47` `FOT_TX_END[15:8]`
- `0x3164` = `0x8b` `FOT_TX_END[7:0]`
- `0x3165` = `0x67` `FOT_PS1_END[15:8]`
- `0x3166` = `0xc5` `FOT_PS1_END[7:0]`
- `0x3167` = `0x74` `FOT_PC_END[15:8]`
- `0x3168` = `0xa9` `FOT_PC_END[7:0]`
- `0x3169` = `0x75` `FOT_CNT_MAX[15:8]`
- `0x316a` = `0x76` `FOT_CNT_MAX[7:0]`
- `0x314b` = `0x01` `SH_LEN`
- `0x314c` = `0x26` `FOT_LEN`
- `0x3021` = `0x0c` `DC_SR_STATUS, DC_SR_ST, SR_ST, MIPI_ESCAPE, FSYNC_SOFT`
- `0x3006` = `0x00` `RESET_MIPI_SOFT, RESET_FUNC_SOFT, PWDN_ULPS, PWDN_SOFT, RESET_SOFT`
- delay `1` ms
- `0x300e` = `0x01` `FSYNC_MOD, SLAVE_MOD, EXP_MOD, IMG_EN`
