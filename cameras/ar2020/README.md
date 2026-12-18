# onsemi AR2020 on Raspberry Pi 5

This folder is the Raspberry Pi 5 driver for the Camemake module that uses the [onsemi AR2020](https://www.onsemi.com/products/image-sensors/industrial-image-sensors/ar2020), a 20-megapixel rolling-shutter sensor. The module is the [AR2020 20MP FF for Raspberry Pi](https://www.camemake.eu/shop/cm-mipi-ar2020-rpi-ar2020-20mp-ff-for-raspberry-pi-1110).

The mode that streamed is 5120×3840, RAW10, RGGB, 4 MIPI lanes, 860 MHz link, on CAM/DISP 0. The register list was written for a 20 MHz clock. The crystal is on the module. A 3 frame capture filled every buffer. The receiver logged `Using a link rate of 1720 Mbps`.

## Use it

On the Raspberry Pi, from the top of this repository:

```bash
bash install.sh ar2020
sudo reboot
bash view.sh ar2020
```

Open the address the second command prints. It looks like `http://192.168.x.x:8090/`. The full steps, including how to plug the flex into CAM/DISP 0, are in the [main guide](../../README.md).

## What you should see

A color picture. The page keeps one RGGB block out of every 4 by 4, so the preview is 640×480 and the tint is only approximate. The page updates several times a second.

## For someone wiring this into their own software

I2C address `0x36`. Chip id at `0x0016` is `0x0653`. The register address is 16 bits. A value is 8 bits or 16 bits, and each row in the list says which.

5120×3840, RAW10, RGGB, fourcc `pRAA`, 6400 bytes per line, `sizeimage` 24576000. 4 lanes. Link 860 MHz.

GPIO 34 is the reset and it is active low. The chip answers only while that pin is high. Do not drive GPIO 35. The crystal is the clock.

Every register this driver writes, and what each named one does, is in [REGISTERS.md](REGISTERS.md). The rest of the numbers are in [DETAILS.md](../../DETAILS.md).
