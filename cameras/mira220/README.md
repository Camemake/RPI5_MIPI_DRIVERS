# ams OSRAM Mira220 on Raspberry Pi 5

This folder is the Raspberry Pi 5 driver for the Camemake module that uses the [ams OSRAM Mira220](https://ams-osram.com/products/sensor-solutions/cmos-image-sensors/ams-mira220), a 2.2-megapixel global-shutter sensor. Contact Camemake for the module.

The mode that streamed is 1600×1400, color RAW12, 2 MIPI lanes, 750 MHz link, on CAM/DISP 0. The clock is the crystal on the module, 38.4 MHz. An 8-frame capture filled every buffer. The receiver logged `Using a link rate of 1500 Mbps`. The browser preview shows that picture at half resolution, about 6 frames a second.

ams OSRAM:

- https://ams-osram.com/products/sensor-solutions/cmos-image-sensors/ams-mira220
- https://look.ams-osram.com/m/7591efdbe4af32dc/original/Mira220-1-2-7-2-2-MP-NIR-enhanced-global-shutter-image-sensor.pdf

## Use it

On the Raspberry Pi, from the top of this repository:

```bash
bash install.sh mira220
sudo reboot
bash view.sh mira220
```

Open the address the second command prints. It looks like `http://192.168.x.x:8090/`. The full steps, including how to plug the flex into CAM/DISP 0, are in the [main guide](../../README.md).

## What you should see

A color picture. The preview samples each 2×2 block down to one pixel, so the tint is only approximate, and the page is half of 1600×1400. It updates about 6 times a second.

## For someone wiring this into their own software

I2C address `0x54`. Registers are 16-bit address and 8-bit value. The driver reads the variant from OTP. This module probed, and the pad format is GRBG, so the driver took the color path.

1600×1400, RAW12, GRBG, fourcc `pgCC`, 2400 bytes per line, `sizeimage` 3360000. 2 lanes. Link 750 MHz. The receiver logs `Using a link rate of 1500 Mbps`.

GPIO 34 is the camera-power pin. The driver raises it while the sensor is on. Do not drive GPIO 35. The crystal is the clock.

The named controls, the stream sequence, and the register list are in [REGISTERS.md](REGISTERS.md). The rest of the numbers are in [DETAILS.md](../../DETAILS.md).
