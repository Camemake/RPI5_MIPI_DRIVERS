# SmartSens SC855SL on Raspberry Pi 5

This folder is the Raspberry Pi 5 driver for the Camemake module that uses the [SmartSens SC855SL](https://www.smartsenstech.com/en/sl_products). The SC855SL replaces the SC850SL. The module is sold as the [SC850SL](https://www.camemaker.com/shop/sc850sl-smartsens-sc850sl-8mp-smartclarity-2-rolling-60fps-2037).

The mode that streamed is 3840×2160, RAW10, BGGR, 4 MIPI lanes, 348 MHz link, on CAM/DISP 0. The crystal on the module is 24 MHz. The receiver logged `Using a link rate of 696 Mbps`.

## Use it

On the Raspberry Pi, from the top of this repository:

```bash
bash install.sh sc855sl
sudo reboot
bash view.sh sc855sl
```

Open the address the second command prints. It looks like `http://192.168.x.x:8090/`. The full steps, including how to plug the flex into CAM/DISP 0, are in the [main guide](../../README.md).

## What you should see

A color picture of the scene in front of the lens, drawn at half of 3840×2160, about 2 frames a second.

## For someone wiring this into their own software

I2C address `0x30`. Chip id at `0x3107` is `0xb19f`. Registers are 16-bit address and 8-bit value. The earlier SC850SL id at that address is `0x9d1e`.

3840×2160, RAW10, BGGR, fourcc `pBAA`, 4800 bytes per line, `sizeimage` 10368000. 4 lanes. `0x3018` = `0x72` is the 4-lane setting. Link 348 MHz. The receiver logs `Using a link rate of 696 Mbps`.

GPIO 34 is the reset and it is active low. The chip answers only while that pin is high. Do not drive GPIO 35. The crystal is the clock.

Every register this driver writes is in [REGISTERS.md](REGISTERS.md). The rest of the numbers are in [DETAILS.md](../../DETAILS.md).
