# Kaimou GS2.3 on Raspberry Pi 5

This folder is the Raspberry Pi 5 driver for the Camemake module that uses the [Kaimou GS2.3](https://www.kaimou-semiconductor.com/), a 2.3-megapixel global-shutter sensor. Kaimou's measured numbers are on the [GS2.3 specification](https://www.kaimou-semiconductor.com/specification), and the short datasheet is [here](https://www.kaimou-semiconductor.com/kaimou-semiconductor/gs2.3-short-datasheet.pdf). Contact Camemake for the module.

The mode that streamed is 1920×1200, RAW10, GRBG, 2 MIPI lanes, 202.5 MHz link, on CAM/DISP 0. The list was written for a 27 MHz clock. The crystal is on the module. The receiver logged `Using a link rate of 405 Mbps`.

## Use it

On the Raspberry Pi, from the top of this repository:

```bash
bash install.sh gs23
sudo reboot
bash view.sh gs23
```

Open the address the second command prints. It looks like `http://192.168.x.x:8090/`. The full steps, including how to plug the flex into CAM/DISP 0, are in the [main guide](../../README.md).

## What you should see

A color picture at 1920×1200. The preview fills in the missing color at each pixel, so the tint is only approximate. The browser page updates a few times a second because each frame is the full picture.

## For someone wiring this into their own software

I2C address `0x30`. Chip id at `0x3000` is `0x2021`. Registers are 16-bit address and 8-bit value.

1920×1200, RAW10, GRBG, fourcc `pgAA`, 2400 bytes per line. 2 lanes. Link 202.5 MHz. The receiver logs `Using a link rate of 405 Mbps`.

GPIO 34 is the reset and it is active low. The chip answers only while that pin is high. Do not drive GPIO 35. The crystal is the clock.

Every register this driver writes, and what each named one does, is in [REGISTERS.md](REGISTERS.md). That file also lists the frame-sync, trigger, and strobe fields. The streamed mode is free-running master mode. The rest of the numbers are in [DETAILS.md](../../DETAILS.md).
