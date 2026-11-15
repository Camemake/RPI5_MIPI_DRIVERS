# onsemi AR0145CS on Raspberry Pi 5

This folder is the Raspberry Pi 5 driver for the Camemake module that uses the [onsemi AR0145CS](https://www.onsemi.com/products/sensors/image-sensors/ar0145), a 1-megapixel global-shutter sensor. Contact Camemake for the module.

The mode that streamed is 1280×800, RAW10, GRBG, 2 MIPI lanes, 270 MHz link, on CAM/DISP 0. The crystal is on the module. onsemi lists 120 frames per second for this size. A 2 second capture on the Pi held 222 frames.

## Use it

On the Raspberry Pi, from the top of this repository:

```bash
bash install.sh ar0145
sudo reboot
bash view.sh ar0145
```

Open the address the second command prints. It looks like `http://192.168.x.x:8090/`. The full steps, including how to plug the flex into CAM/DISP 0, are in the [main guide](../../README.md).

## What you should see

A color picture at 1280×800. The preview fills in the missing color at each pixel, so the tint is only approximate. The browser page updates a few times a second because each frame is the full picture.

## For someone wiring this into their own software

I2C address `0x36`. Chip id at `0x3000` is `0x1750`. Registers are 16-bit address and 16-bit value.

1280×800, RAW10, GRBG, fourcc `pgAA`, 1600 bytes per line. 2 lanes. Link 270 MHz. The receiver logs `Using a link rate of 540 Mbps`.

GPIO 34 is XSHUTDOWN and it is active low. The chip answers only while that pin is high. Do not drive GPIO 35. The crystal is the clock.

Every register this driver writes is in [REGISTERS.md](REGISTERS.md). The rest of the numbers are in [DETAILS.md](../../DETAILS.md).
