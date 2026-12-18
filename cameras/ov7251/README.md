# OMNIVISION OV7251 on Raspberry Pi 5

This folder is the Raspberry Pi 5 setup for the Camemake module that uses the [OMNIVISION OV7251](https://www.ovt.com/products/ov7251/), a VGA monochrome global-shutter sensor. The module is the [OV7251 VGA FF for Raspberry Pi](https://www.camemake.eu/shop/cm-mipi-ov7251-rpi-ov7251-vga-ff-for-raspberry-pi-1083).

The mode that streamed is 640×480, mono RAW10, 1 MIPI lane, 240 MHz link, on CAM/DISP 0. The list was written for a 24 MHz clock. The crystal is on the module. The receiver logged `Using a link rate of 480 Mbps`. The Pi kernel supplies the `ov7251` driver. This folder supplies the CAM/DISP 0 overlay and the preview.

## Use it

On the Raspberry Pi, from the top of this repository:

```bash
bash install.sh ov7251
sudo reboot
bash view.sh ov7251
```

Open the address the second command prints. It looks like `http://192.168.x.x:8090/`. The full steps, including how to plug the flex into CAM/DISP 0, are in the [main guide](../../README.md).

## What you should see

A gray picture at 640×480, about 30 frames a second. This sensor has no color filters. The preview keeps the bright part of each pixel and draws it as gray.

## For someone wiring this into their own software

I2C address `0x60`. Chip id at `0x300a` is `0x7750`. This module's revision nibble at `0x3029` is `0x7`, which the driver prints as revision 1F. Registers are 16-bit address and 8-bit value.

640×480, mono RAW10, fourcc `Y10P`, 800 bytes per line. 1 lane. Link 240 MHz. The receiver logs `Using a link rate of 480 Mbps`.

GPIO 34 is the camera-power pin. The driver raises it while the sensor is on. Do not drive GPIO 35. The crystal is the clock.

The named controls, the 30 frame-per-second timing, and the external-trigger bits are in [REGISTERS.md](REGISTERS.md). The rest of the numbers are in [DETAILS.md](../../DETAILS.md).
