# Kaimou GS2.3 on Raspberry Pi 5

This folder is the Raspberry Pi 5 driver for the Kaimou GS2.3, a 2.3-megapixel global-shutter sensor. The sensor page is https://www.kaimou-semiconductor.com/.

Kaimou:

- https://www.kaimou-semiconductor.com/
- https://www.kaimou-semiconductor.com/specification
- https://www.kaimou-semiconductor.com/kaimou-semiconductor/gs2.3-short-datasheet.pdf

The mode that streamed is 1920×1200, RAW10, RGGB, 4 MIPI lanes, 405 MHz link, on CAM/DISP 0. The list was written for a 27 MHz clock. The crystal is on the module. The receiver logged `Using a link rate of 810 Mbps`. Frame length 2222 is 60 frames a second. Vertical blanking selects 10, 20, 30, or 60.

## Use it

On the Raspberry Pi, from the top of this repository:

```bash
bash install.sh gs23
sudo reboot
bash view.sh gs23
```

Open the address the second command prints. It looks like `http://192.168.x.x:8090/`. The full steps, including how to plug the flex into CAM/DISP 0, are in the [main guide](../../README.md).

The raw preview is the half-size RGGB sample. The tuned PiSP picture is a second step, after that reboot:

```bash
bash cameras/gs23/install_isp.sh
bash cameras/gs23/view_isp.sh
```

`install_isp.sh` builds Raspberry Pi libcamera with the GS2.3 helper and installs [gs23.json](gs23.json). The packaged `rpicam-hello` does not include that helper. The ISP steps, the tuning values, the HDR curve checks, and the libcamera environment are in [ISP.md](ISP.md). A later tuning file is copied to `/usr/local/share/libcamera/ipa/rpi/pisp/gs23.json` and the ISP preview is restarted. That copy does not need another libcamera build.

## What you should see

The raw preview is a color picture of the 1920×1200 frame, at half size, with the raw channels balanced.

The ISP page is the full 1920×1200 picture after PiSP, white balance, colour shading, and the colour matrix in `gs23.json`. The AWB curve in that file is `0.5718, 0.6383`. The raw preview page has 10, 20, 30, and 60 fps buttons.

The driver turns the on-sensor tone curve on at stream start: `0x4a00=0x00`, then `0x4a02=0x01`. That curve is the HDR path. It lifts the raw black from about 64 DN to about 246 DN, so `gs23.json` uses black level 15744, with separate red, green, and blue floors.

## For someone wiring this into their own software

I2C address `0x30`. Chip id at `0x3000` is `0x2021`. Registers are 16-bit address and 8-bit value.

1920×1200, RAW10, RGGB, fourcc `pRAA`, 2400 bytes per line. 4 lanes. Link 405 MHz. The receiver logs `Using a link rate of 810 Mbps`.

The driver exposes exposure, analogue gain, and vertical blanking. Exposure is a line count. Analogue gain code is `1024 - 1024 / gain`. Pixel rate is 293333333. Frame length 2222 is 60 fps. Frame length 13333 is 10 fps.

GPIO 34 is the reset and it is active low. The chip answers only while that pin is high. Do not drive GPIO 35. The crystal is the clock.

Every register this driver writes, and what each named one does, is in [REGISTERS.md](REGISTERS.md). That file also lists the frame-sync, trigger, and strobe fields. The streamed mode is free-running master mode.

Trigger and sync are a separate option. The FPC has two solder pads for them. The 22-pin connector does not carry those pads. Solder the trigger pad to GPIO 23 and the sync pad to GPIO 22 through a 1.8 V level shifter, then set `dtoverlay=gs23,trigger`. The wiring, the boot line, and the pulse commands are in [TRIGGER.md](TRIGGER.md). The rest of the numbers are in [DETAILS.md](../../DETAILS.md).
