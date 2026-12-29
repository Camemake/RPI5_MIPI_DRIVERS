# Raspberry Pi 5 MIPI camera drivers

Camemake publishes these open-source MIPI CSI-2 drivers for its Raspberry Pi camera modules. Each driver was tested on a Raspberry Pi 5, on the socket printed CAM/DISP 0, and produced a picture. The sensors are the SmartSens SC450AI, OMNIVISION OX05B1S, GalaxyCore GC4023, Himax HM2170, SmartSens SC233HGS, Sony IMX675, Sony IMX586, OMNIVISION OV9281, onsemi AR0234CS, Sony IMX908, OmniVision OV5640, onsemi AR1335, SmartSens SC835HAI, SmartSens SC132GS, onsemi AR0145CS, onsemi AR2020, Kaimou GS2.3, OMNIVISION OV7251, and ams OSRAM Mira220.

The Raspberry Pi camera app does not list these modules. The picture is a browser page on port 8090. Raw V4L2 is the path that works: a Linux kernel module, a device-tree overlay, and the preview in this repository.

Camemake publishes these drivers so you can start. They are a starting point, not a full camera application, and Camemake does not provide deep support for them.

## What you need

- A Raspberry Pi 5 with the 64-bit Raspberry Pi OS
- A power supply that can actually feed the Pi. A weak supply drops frames.
- The Camemake module made for Raspberry Pi, not the universal flex and not a USB module
- The flex plugged into the socket printed **CAM/DISP 0**

Hold the Pi so you can read the logo. CAM/DISP 0 and CAM/DISP 1 are the two small connectors on the edge closest to you, between the micro-HDMI sockets and the Ethernet port. Use the one printed CAM/DISP 0. It is the connector closer to the Ethernet port. These drivers do not use CAM/DISP 1.

Only one camera can be installed at a time. The boot file has room for one of these overlays.

## Plug the camera in

1. Shut the Pi down and unplug the power.
2. Find the CAM/DISP 0 socket. Lift the black latch with a fingernail. It is small. Lift it evenly.
3. Slide the flex in until it stops. The metal contacts face the circuit board. The printed side faces the latch.
4. Push the latch closed so the flex does not pull out.
5. Power the Pi back on.

If a later check says the camera is missing, power off and seat the flex again. Do not force the latch.

## Install the driver

On the Pi, open a terminal and run:

```bash
sudo apt update
sudo apt full-upgrade
sudo reboot
```

After the reboot:

```bash
git clone https://github.com/Camemake/RPI5_MIPI_DRIVERS.git
cd RPI5_MIPI_DRIVERS
bash install.sh imx586
sudo reboot
```

Change `imx586` to the name of your camera. The names are in the table below. `install.sh` builds the driver for the kernel that is running, copies it into place, and writes the boot file. It asks for your password. A copy of the old boot file is kept next to it, with `.bak-camemake` on the end.

## See the picture

After that second reboot:

```bash
cd RPI5_MIPI_DRIVERS
bash view.sh imx586
```

The terminal prints an address like `http://192.168.1.50:8090/`. Open that address in a browser on a computer connected to the same network. Leave the terminal window open. Ctrl+C stops the preview.

The page shows the picture at half the sensor size, with a simple color balance. It is a viewer so you can see that the camera works. It is not a recording application, and it does not adjust exposure on its own except for the fixed settings already in each driver.

## Which camera

The sensor link goes to the company that makes the chip. That page describes the sensor. The mode in this repository is the one that streamed on a Raspberry Pi 5. A frame rate on the maker's page is the chip's catalog rate, not the rate of this preview.

| Module | Sensor | Raspberry Pi module | Command |
| --- | --- | --- | --- |
| [SC450AI](cameras/sc450ai/README.md) | [SmartSens SC450AI](https://www.smartsenstech.com/en/mpage?id=142) | [4MP for Raspberry Pi](https://www.camemake.eu/shop/cm-mipi-sc450ai-rpi-sc450ai-4mp-ff-for-raspberry-pi-1096) | `bash install.sh sc450ai` |
| [OX05B1S](cameras/ox05b1s/README.md) | [OMNIVISION OX05B1S](https://www.ovt.com/products/ox05b/) | [5MP for Raspberry Pi](https://www.camemake.eu/shop/cm-mipi-ox05b1s-rpi-ox05b1s-5mp-ff-for-raspberry-pi-1088) | `bash install.sh ox05b1s` |
| [GC4023](cameras/gc4023/README.md) | [GalaxyCore](https://www.gcoreinc.com/) GC4023 | [2.5MP for Raspberry Pi](https://www.camemake.eu/shop/cm-mipi-gc4023-rpi-gc4023-2-5mp-ff-for-raspberry-pi-1095) | `bash install.sh gc4023` |
| [HM2170](cameras/hm2170/README.md) | [Himax HM2170](https://www.himax.com.tw/products/cmos-image-sensor/image-sensors/) | [2MP for Raspberry Pi](https://www.camemake.eu/shop/cm-mipi-hm2170-rpi-hm2170-2mp-ff-for-raspberry-pi-1082) | `bash install.sh hm2170` |
| [SC233HGS](cameras/sc233hgs/README.md) | [SmartSens SC233HGS](https://www.smartsenstech.com/en/mpage?id=212) | [2MP for Raspberry Pi](https://www.camemake.eu/shop/cm-mipi-sc233hgs-rpi-sc233hgs-2mp-ff-for-raspberry-pi-1092) | `bash install.sh sc233hgs` |
| [IMX675](cameras/imx675/README.md) | [Sony IMX675](https://www.sony-semicon.com/en/news/2022/2022072001.html) | [5MP for Raspberry Pi](https://www.camemake.eu/shop/cm-mipi-imx675-rpi-imx675-5mp-ff-for-raspberry-pi-1105) | `bash install.sh imx675` |
| [IMX586](cameras/imx586/README.md) | [Sony IMX586](https://www.sony.com/en/SonyInfo/News/Press/201807/18-060E/) | [48MP for Raspberry Pi](https://www.camemake.eu/shop/cm-mipi-imx586-rpi-imx586-48mp-ff-for-raspberry-pi-1104) | `bash install.sh imx586` |
| [OV9281](cameras/ov9281/README.md) | [OMNIVISION OV9281](https://www.ovt.com/products/ov9281/) | [1MP for Raspberry Pi](https://www.camemake.eu/shop/cm-mipi-ov9281-rpi-ov9281-1mp-ff-for-raspberry-pi-1107) | `bash install.sh ov9281` |
| [AR0234CS](cameras/ar0234cs/README.md) | [onsemi AR0234CS](https://www.onsemi.com/products/sensors/image-sensors/ar0234cs) | [2MP for Raspberry Pi](https://www.camemake.eu/shop/cm-mipi-ar0234cs-rpi-ar0234cs-2mp-ff-for-raspberry-pi-1106) | `bash install.sh ar0234cs` |
| [IMX908](cameras/imx908/README.md) | Sony IMX908 | Contact Camemake | `bash install.sh imx908` |
| [OV5640](cameras/ov5640/README.md) | OmniVision OV5640 | [5MP for Raspberry Pi](https://www.camemake.eu/shop/cm-mipi-ov5640-rpi-ov5640-5mp-ff-for-raspberry-pi-1085) | `bash install.sh ov5640` |
| [AR1335](cameras/ar1335/README.md) | [onsemi AR1335](https://www.onsemi.com/products/sensors/image-sensors/ar1335) | [13MP for Raspberry Pi](https://www.camemake.eu/shop/cm-mipi-ar1335-rpi-ar1335-13mp-ff-for-raspberry-pi-1098) | `bash install.sh ar1335` |
| [SC835HAI](cameras/sc835hai/README.md) | [SmartSens SC835HAI](https://www.smartsenstech.com/en/ai_products) | Contact Camemake | `bash install.sh sc835hai` |
| [SC132GS](cameras/sc132gs/README.md) | [SmartSens SC132GS](https://www.smartsenstech.com/en/gs_products) | [1MP for Raspberry Pi](https://www.camemake.eu/shop/cm-mipi-sc132gs-rpi-sc132gs-1mp-ff-for-raspberry-pi-1101) | `bash install.sh sc132gs` |
| [AR0145](cameras/ar0145/README.md) | [onsemi AR0145CS](https://www.onsemi.com/products/sensors/image-sensors/ar0145) | Contact Camemake | `bash install.sh ar0145` |
| [AR2020](cameras/ar2020/README.md) | [onsemi AR2020](https://www.onsemi.com/products/image-sensors/industrial-image-sensors/ar2020) | [20MP for Raspberry Pi](https://www.camemake.eu/shop/cm-mipi-ar2020-rpi-ar2020-20mp-ff-for-raspberry-pi-1110) | `bash install.sh ar2020` |
| [GS2.3](cameras/gs23/README.md) | [Kaimou GS2.3](https://www.kaimou-semiconductor.com/) | [2.3MP global shutter](https://www.kaimou-semiconductor.com/) | `bash install.sh gs23` |
| [OV7251](cameras/ov7251/README.md) | [OMNIVISION OV7251](https://www.ovt.com/products/ov7251/) | [VGA for Raspberry Pi](https://www.camemake.eu/shop/cm-mipi-ov7251-rpi-ov7251-vga-ff-for-raspberry-pi-1083) | `bash install.sh ov7251` |
| [Mira220](cameras/mira220/README.md) | [ams OSRAM Mira220](https://ams-osram.com/products/sensor-solutions/cmos-image-sensors/ams-mira220) | Contact Camemake | `bash install.sh mira220` |
| [SC855SL](cameras/sc855sl/README.md) | [SmartSens SC855SL](https://www.smartsenstech.com/en/sl_products) | [SC850SL](https://www.camemaker.com/shop/sc850sl-smartsens-sc850sl-8mp-smartclarity-2-rolling-60fps-2037) | `bash install.sh sc855sl` |

All of the Raspberry Pi modules are listed at [Raspberry Pi MIPI camera modules](https://www.camemake.eu/raspberry-pi-camera-modules-rpi). Chip id, lanes, link frequency, and the packed format are in [DETAILS.md](DETAILS.md).

The OX05B1S preview looks magenta. That sensor sees infrared as well as color, and this simple viewer does not separate the infrared. A magenta picture means the camera is streaming.

The OV9281 preview is gray, at the full 1280×800, about 20 frames a second. It is a monochrome global-shutter sensor. OMNIVISION's page lists 120 frames per second at a 24 MHz clock. This module's crystal is 27 MHz, and the tested link is 450 MHz. GPIO 34 is the camera-power pin and the driver raises it while the sensor is on. Do not drive a clock into GPIO 35. The Pi's own OV9281 overlay is for the other camera socket and a 24 MHz clock. `install.sh` keeps that in-kernel driver from binding. The module is the [OV9281 1MP FF for Raspberry Pi](https://www.camemake.eu/shop/cm-mipi-ov9281-rpi-ov9281-1mp-ff-for-raspberry-pi-1107).

The AR0234CS preview is color, at the full 1920×1200. onsemi lists 120 frames per second for that size. The register list was written for a 24 MHz clock, and this module's crystal is 27 MHz, so the tested link is 506.25 MHz. The page updates a few times a second because it draws every pixel. The PiSP picture is a second step, with `bash cameras/ar0234cs/install_isp.sh` and `bash cameras/ar0234cs/view_isp.sh`. The tuning file is `cameras/ar0234cs/ar0234cs.json`.

The IMX908 preview is color, at half of 3856×2176. The clock is the crystal on the module. The tested link is 720 MHz, on 2 lanes. Contact Camemake for this module.

The OV5640 preview is color, 640×480, at about 30 frames per second. This module's crystal is 24 MHz, not 27 MHz. Connector pin 6 is the power-down pin and it is GPIO 34. That pin has to stay low. Driving it high, which is what the Pi's camera-power GPIO does, makes the chip ignore I2C. The driver in this repository holds the pin low. The module is the [OV5640 5MP FF for Raspberry Pi](https://www.camemake.eu/shop/cm-mipi-ov5640-rpi-ov5640-5mp-ff-for-raspberry-pi-1085).

The AR1335 preview is color, at half of 4208×3120. The crystal on the module is 24 MHz. GPIO 34 is XSHUTDOWN and has to stay high. Do not drive a clock into GPIO 35.

The SC835HAI preview is color, at half of 3840×2160. The crystal on the module is 24 MHz. GPIO 34 is the reset and has to stay high. Do not drive a clock into GPIO 35. Contact Camemake for this module.

The SC132GS preview is color, at half of 1080×1280. The crystal on the module is 27 MHz. GPIO 34 is PWDN and has to stay high. Do not drive a clock into GPIO 35.

The AR0145 preview is color, at the full 1280×800. The crystal on the module is 27 MHz. GPIO 34 is XSHUTDOWN and has to stay high. Do not drive a clock into GPIO 35. Contact Camemake for this module.

The AR2020 preview is color, at 640×480 from the 5120×3840 frame. The register list was written for a 20 MHz clock. The crystal is on the module. GPIO 34 is the reset and has to stay high. Do not drive a clock into GPIO 35. The module is the [AR2020 20MP FF for Raspberry Pi](https://www.camemake.eu/shop/cm-mipi-ar2020-rpi-ar2020-20mp-ff-for-raspberry-pi-1110).

The SC233HGS preview is the raw color picture, at half of 1920×1200, about 10 frames a second. After the driver is installed, `bash cameras/sc233hgs/install_isp.sh` builds libcamera with the SC233HGS helper and installs the PiSP tuning file `cameras/sc233hgs/sc233hgs.json`. `bash cameras/sc233hgs/view_isp.sh` then shows the full 1920×1200 ISP picture. Those steps are in [cameras/sc233hgs/ISP.md](cameras/sc233hgs/ISP.md).

The GS2.3 preview is the raw color picture, at half of 1920×1200. The crystal on the module is 27 MHz. GPIO 34 is the reset and has to stay high. Do not drive a clock into GPIO 35. After the driver is installed, `bash cameras/gs23/install_isp.sh` builds libcamera with the GS2.3 helper and installs the PiSP tuning file `cameras/gs23/gs23.json`. `bash cameras/gs23/view_isp.sh` then shows the full 1920×1200 ISP picture. Those steps are in [cameras/gs23/ISP.md](cameras/gs23/ISP.md). Trigger and sync are two solder pads on the FPC. Wire those pads and set `dtoverlay=gs23,trigger`. Those steps are in [cameras/gs23/TRIGGER.md](cameras/gs23/TRIGGER.md). Kaimou: https://www.kaimou-semiconductor.com/ and https://www.kaimou-semiconductor.com/specification and https://www.kaimou-semiconductor.com/kaimou-semiconductor/gs2.3-short-datasheet.pdf.

The OV7251 preview is gray, at the full 640×480, about 30 frames a second. It is a monochrome global-shutter sensor. The crystal on the module is 24 MHz. GPIO 34 is the camera-power pin and the driver raises it while the sensor is on. Do not drive a clock into GPIO 35. The module is the [OV7251 VGA FF for Raspberry Pi](https://www.camemake.eu/shop/cm-mipi-ov7251-rpi-ov7251-vga-ff-for-raspberry-pi-1083).

The Mira220 preview is color, at half of 1600×1400, about 6 frames a second. It is a global-shutter sensor. The crystal on the module is 38.4 MHz. GPIO 34 is the camera-power pin and the driver raises it while the sensor is on. Do not drive a clock into GPIO 35. ams OSRAM: https://ams-osram.com/products/sensor-solutions/cmos-image-sensors/ams-mira220 and https://look.ams-osram.com/m/7591efdbe4af32dc/original/Mira220-1-2-7-2-2-MP-NIR-enhanced-global-shutter-image-sensor.pdf. Contact Camemake for the module.

The SC855SL preview is color, at half of 3840×2160, about 2 frames a second. It replaces the SC850SL, and the module is sold as the [SC850SL](https://www.camemaker.com/shop/sc850sl-smartsens-sc850sl-8mp-smartclarity-2-rolling-60fps-2037). The die reads `0xb19f`. The crystal on the module is 24 MHz. GPIO 34 is the reset and has to stay high. Do not drive a clock into GPIO 35. SmartSens lists it on the [SL series page](https://www.smartsenstech.com/en/sl_products).

The IMX586 browser page updates at about 2 pictures a second. Each frame is about 15 MB, and the viewer draws every one. The driver is using the 4000×3000 binned mode, which is the mode that was tested. Sony describes an 8000×6000 array on the sensor page. That mode is not in this package.

## If the page stays black

Run this and read the last lines that mention your camera:

```bash
dmesg | grep -i -E "sc450ai|ox05b1s|gc4023|hm2170|sc233hgs|imx675|imx586|ov9281|ar0234cs|imx908|ov5640|ar1335|sc835hai|sc132gs|ar0145|ar2020|gs23|ov7251|mira220|sc855sl"
```

- A line with the chip id means the Pi sees the module. Run `bash view.sh` with the same name.
- No line, or an error about the chip id, means the flex, the connector, or the overlay is wrong. Power off, reseat the flex in CAM/DISP 0, and confirm `/boot/firmware/config.txt` contains `camera_auto_detect=0` and one `dtoverlay=` line for your camera.
- `Wrong width or height 640x480` means the preview did not set the picture size. Run `bash view.sh` again. Do not start the preview by opening `/dev/video0` on its own.

A new driver starts at the next reboot. Do not unload the camera driver while a picture is running.

## Questions people ask

### Which Raspberry Pi 5 cameras are in this repository?

Twenty Camemake MIPI modules: SmartSens SC450AI, OMNIVISION OX05B1S, GalaxyCore GC4023, Himax HM2170, SmartSens SC233HGS, Sony IMX675, Sony IMX586, OMNIVISION OV9281, onsemi AR0234CS, Sony IMX908, OmniVision OV5640, onsemi AR1335, SmartSens SC835HAI, SmartSens SC132GS, onsemi AR0145CS, onsemi AR2020, Kaimou GS2.3, OMNIVISION OV7251, ams OSRAM Mira220, and SmartSens SC855SL. Install the one that matches the module, with `bash install.sh` and the name from the table.

### Where do these drivers plug in?

CAM/DISP 0 on a Raspberry Pi 5. That socket is the one closer to the Ethernet port. The overlay connects the sensor to `csi0`. CAM/DISP 1 is a different receiver, and these overlays do not use it.

### Why is the camera missing from rpicam-hello?

The packaged Raspberry Pi camera stack has no helper for these sensors. `rpicam-hello` and libcamera leave them off the camera list. The kernel driver in the matching folder is what streams, and `view.sh` shows the picture at `http://<the-pi>:8090/`. The GS2.3 and the SC233HGS are the exceptions after `bash cameras/gs23/install_isp.sh` or `bash cameras/sc233hgs/install_isp.sh`: that build adds the matching helper and the tuning file, and `rpicam-hello` then lists the camera when it is pointed at `/usr/local`.

### Is there a Raspberry Pi 5 driver for the Sony IMX586?

Yes. `bash install.sh imx586` installs the tested mode: 4000×3000, RAW10, RGGB, 4 MIPI lanes, 450 MHz link, on CAM/DISP 0. The Sony page describes the 8000×6000 sensor. This package streams the 2×2 binned picture.

### Is there a Raspberry Pi 5 driver for the Sony IMX675?

Yes. `bash install.sh imx675` installs 2608×1960, RAW10, GRBG, 2 lanes, 800 MHz link. Sony Semiconductor Solutions describes the IMX675 on its [security-sensor announcement](https://www.sony-semicon.com/en/news/2022/2022072001.html).

### Is there a Raspberry Pi 5 driver for the onsemi AR0234CS?

Yes. `bash install.sh ar0234cs` installs the tested color mode: 1920×1200, RAW10, GRBG, 2 MIPI lanes, 506.25 MHz link, on CAM/DISP 0. onsemi describes the sensor at [AR0234CS](https://www.onsemi.com/products/sensors/image-sensors/ar0234cs). The catalog rate on that page is 120 frames per second. This package's register list was written for 24 MHz, and the module crystal is 27 MHz, so the link used here is 506.25 MHz. A 3 second capture held 160 frames. The mono AR0234, chip id 0x1a56, is a different part. The PiSP steps are in `cameras/ar0234cs/ISP.md`.

### Is there a Raspberry Pi 5 driver for the Sony IMX908?

Yes. `bash install.sh imx908` installs the tested mode: 3856×2176, RAW10, RGGB, 2 MIPI lanes, 720 MHz link, on CAM/DISP 0. The clock is the crystal on the module. A 1 second capture held 21 frames. The preview is half of that picture. Contact Camemake for the module.

### Is there a Raspberry Pi 5 driver for the onsemi AR1335?

Yes. `bash install.sh ar1335` installs the tested mode: 4208×3120, RAW10, GRBG, 4 MIPI lanes, 276 MHz link, on CAM/DISP 0. The crystal on the module is 24 MHz. The chip answers at I2C `0x36`, and the id at `0x0000` is `0x0153`. GPIO 34 is XSHUTDOWN, active low, and the driver holds it high. Do not drive GPIO 35.

### Is there a Raspberry Pi 5 driver for the SmartSens SC132GS?

Yes. `bash install.sh sc132gs` installs the tested mode: 1080×1280, RAW10, BGGR, 2 MIPI lanes, 202.5 MHz link, on CAM/DISP 0. The crystal on the module is 27 MHz. The chip answers at I2C `0x30`, and the id at `0x3107` is `0x0132`. GPIO 34 is PWDN, active low, and the driver holds it high. Do not drive GPIO 35. SmartSens lists this sensor on its [global-shutter page](https://www.smartsenstech.com/en/gs_products). The preview is half of that picture, about 17 frames a second.

### Is there a Raspberry Pi 5 driver for the ams OSRAM Mira220?

Yes. `bash install.sh mira220` installs the tested mode: 1600×1400, RAW12, GRBG, 2 MIPI lanes, 750 MHz link, on CAM/DISP 0. The crystal on the module is 38.4 MHz. The chip answers at I2C `0x54`. GPIO 34 is the camera-power pin, and the driver raises it while the sensor is on. Do not drive GPIO 35. ams OSRAM describes the sensor at [Mira220](https://ams-osram.com/products/sensor-solutions/cmos-image-sensors/ams-mira220). The datasheet is [Mira220 1/2.7” 2.2 MP NIR enhanced global shutter image sensor](https://look.ams-osram.com/m/7591efdbe4af32dc/original/Mira220-1-2-7-2-2-MP-NIR-enhanced-global-shutter-image-sensor.pdf). The catalog rate on that page is 90 frames per second, and the catalog output rate is 1500 Mbps. The receiver logged `Using a link rate of 1500 Mbps`. An 8-frame capture filled every buffer. The preview is half of that picture, about 6 frames a second. Contact Camemake for the module.

### Is there a Raspberry Pi 5 driver for the SmartSens SC855SL?

Yes. `bash install.sh sc855sl` installs the tested mode: 3840×2160, RAW10, BGGR, 4 MIPI lanes, 348 MHz link, on CAM/DISP 0. The crystal on the module is 24 MHz. The chip answers at I2C `0x30`, and the id at `0x3107` is `0xb19f`. The SC855SL replaces the SC850SL, whose id is `0x9d1e`, and the module is sold as the [SC850SL](https://www.camemaker.com/shop/sc850sl-smartsens-sc850sl-8mp-smartclarity-2-rolling-60fps-2037). GPIO 34 is the reset, active low, and the driver holds it high. Do not drive GPIO 35. SmartSens lists the sensor on its [SL series page](https://www.smartsenstech.com/en/sl_products). The catalog rate on that page is 60 frames per second. This mode is 30 frames per second at 696 Mbps per lane. The receiver logged `Using a link rate of 696 Mbps`. Four frames filled every buffer. The preview is half of that picture, about 2 frames a second.

### Is there a Raspberry Pi 5 driver for the OMNIVISION OV7251?

Yes. `bash install.sh ov7251` installs the tested mode: 640×480, mono RAW10, 1 MIPI lane, 240 MHz link, on CAM/DISP 0. The list was written for 24 MHz. The crystal is on the module. The chip answers at I2C `0x60`, and the id at `0x300a` is `0x7750`. The Pi kernel supplies the driver. This package supplies the CAM/DISP 0 overlay. GPIO 34 is the camera-power pin, and the driver raises it while the sensor is on. Do not drive GPIO 35. OMNIVISION describes the sensor at [OV7251](https://www.ovt.com/products/ov7251/). The module is the [OV7251 VGA FF for Raspberry Pi](https://www.camemake.eu/shop/cm-mipi-ov7251-rpi-ov7251-vga-ff-for-raspberry-pi-1083). The receiver logged `Using a link rate of 480 Mbps`. A 3 second capture held 88 frames. The preview is the full gray picture.

### Is there a Raspberry Pi 5 driver for the Kaimou GS2.3?

Yes. `bash install.sh gs23` installs the tested mode: 1920×1200, RAW10, RGGB, 4 MIPI lanes, 405 MHz link, on CAM/DISP 0. The list was written for 27 MHz. The crystal is on the module. The chip answers at I2C `0x30`, and the id at `0x3000` is `0x2021`. GPIO 34 is the reset, active low, and the driver holds it high. Do not drive GPIO 35. Kaimou: https://www.kaimou-semiconductor.com/ and https://www.kaimou-semiconductor.com/specification and https://www.kaimou-semiconductor.com/kaimou-semiconductor/gs2.3-short-datasheet.pdf. The receiver logged `Using a link rate of 810 Mbps`. Frame length 2222 is 60 frames a second. The raw preview is the color picture, with 10, 20, 30, and 60 fps buttons. The driver turns the on-sensor tone curve on at stream start. The PiSP tuning file is `cameras/gs23/gs23.json`, with black level 15744 for that curve, separate red, green, and blue floors, AWB curve `0.5718, 0.6383`, and colour shading tables. The ISP steps are in [cameras/gs23/ISP.md](cameras/gs23/ISP.md). Trigger and sync wiring is in [cameras/gs23/TRIGGER.md](cameras/gs23/TRIGGER.md). The sensor page is https://www.kaimou-semiconductor.com/.

### Is there a Raspberry Pi 5 driver for the onsemi AR2020?

Yes. `bash install.sh ar2020` installs the tested mode: 5120×3840, RAW10, RGGB, 4 MIPI lanes, 860 MHz link, on CAM/DISP 0. The register list was written for 20 MHz. The crystal is on the module. The chip answers at I2C `0x36`, and the id at `0x0016` is `0x0653`. GPIO 34 is the reset, active low, and the driver holds it high. Do not drive GPIO 35. onsemi describes the sensor at [AR2020](https://www.onsemi.com/products/image-sensors/industrial-image-sensors/ar2020). The module is the [AR2020 20MP FF for Raspberry Pi](https://www.camemake.eu/shop/cm-mipi-ar2020-rpi-ar2020-20mp-ff-for-raspberry-pi-1110). A 3 frame capture filled every buffer. The preview keeps one color block out of every 4 by 4.

### Is there a Raspberry Pi 5 driver for the onsemi AR0145CS?

Yes. `bash install.sh ar0145` installs the tested mode: 1280×800, RAW10, GRBG, 2 MIPI lanes, 270 MHz link, on CAM/DISP 0. The crystal on the module is 27 MHz. The chip answers at I2C `0x36`, and the id at `0x3000` is `0x1750`. GPIO 34 is XSHUTDOWN, active low, and the driver holds it high. Do not drive GPIO 35. onsemi describes the sensor at [AR0145CS](https://www.onsemi.com/products/sensors/image-sensors/ar0145). The catalog rate on that page is 120 frames per second. A 2 second capture held 222 frames. The preview is the full picture. Contact Camemake for the module.

### Is there a Raspberry Pi 5 driver for the SmartSens SC835HAI?

Yes. `bash install.sh sc835hai` installs the tested mode: 3840×2160, RAW10, BGGR, 2 MIPI lanes, 396 MHz link, on CAM/DISP 0. The crystal on the module is 24 MHz. The chip answers at I2C `0x30`, and the id at `0x3107` is `0xc170`. GPIO 34 is the reset, active low, and the driver holds it high. Do not drive GPIO 35. Contact Camemake for the module.

### Is there a Raspberry Pi 5 driver for the OmniVision OV5640?

Yes. `bash install.sh ov5640` installs the tested mode: 640×480, UYVY, 2 MIPI lanes, 192 MHz link, on CAM/DISP 0. The crystal on the module is 24 MHz. The chip answers at I2C `0x3c`, and the id at `0x300a` is `0x5640`. Connector pin 6 is power-down and it is GPIO 34. That pin is active high. The same GPIO is the Pi's camera-power enable, and driving it high holds this sensor off, so the driver keeps the pin low. A probe error `-121` means the pin was high or the flex was not seated. The module is the [OV5640 5MP FF for Raspberry Pi](https://www.camemake.eu/shop/cm-mipi-ov5640-rpi-ov5640-5mp-ff-for-raspberry-pi-1085).

### Is there a Raspberry Pi 5 driver for the OMNIVISION OV9281?

Yes. `bash install.sh ov9281` installs the tested mode: 1280×800, mono RAW10, 2 MIPI lanes, 450 MHz link, on CAM/DISP 0. The list was written for 24 MHz and 800 Mbps per lane. The crystal is on the module, so the link used here is 450 MHz. The chip answers at I2C `0x60`, and the id at `0x300a` is `0x9281`. GPIO 34 is the camera-power pin, and the driver raises it while the sensor is on. Do not drive GPIO 35. OMNIVISION describes the sensor at [OV9281](https://www.ovt.com/products/ov9281/). The module is the [OV9281 1MP FF for Raspberry Pi](https://www.camemake.eu/shop/cm-mipi-ov9281-rpi-ov9281-1mp-ff-for-raspberry-pi-1107). The Pi kernel also has an `ov9282` driver for this chip, and that driver wants a 24 MHz clock. This package keeps that driver from binding. The receiver logged `Using a link rate of 900 Mbps`. A 3 second capture held 354 frames. The preview is the full gray picture, about 20 frames a second.

### Why is the OMNIVISION OX05B1S picture magenta?

The OX05B1S is an RGB-IR global-shutter sensor. OMNIVISION's page is [OX05B1S](https://www.ovt.com/products/ox05b/). This viewer samples the Bayer picture and leaves the infrared in the color, so the image is magenta. Magenta means the camera is streaming.

### Which flex is the right one?

The Camemake module made for Raspberry Pi. The universal flex and the USB modules use different connectors. The shop pages in the table are the Raspberry Pi versions.

### Who publishes this, and where is the company?

Camemake publishes this repository and sells the modules. Engineering is in Berlare, Belgium. The European office is Mosseveldstraat 57a, 9290 Berlare, Belgium. The shop is [camemake.eu](https://www.camemake.eu/raspberry-pi-camera-modules-rpi). Manufacturing is in China. The same Raspberry Pi modules are sold from that shop to customers outside Europe as well.

## What is in each folder

| File | What it is |
| --- | --- |
| `install.sh` | Builds the driver, installs it, and sets the boot file |
| `view.sh` | Starts the browser preview |
| `cameras/<name>/<name>.c` | The kernel driver |
| `cameras/<name>/regs.inc` | The register list the driver writes, when the list is a separate file |
| `cameras/<name>/REGISTERS.md` | Every register the driver names or writes |
| `cameras/<name>/<name>-overlay.dts` | The Pi 5 device-tree overlay for CAM/DISP 0 |
| `cameras/<name>/live.py` | The preview page |
| `cameras/gs23/gs23.json` | The GS2.3 PiSP tuning file |
| `cameras/gs23/ISP.md` | How to build libcamera for the GS2.3 and open the ISP picture |
| `cameras/sc233hgs/sc233hgs.json` | The SC233HGS PiSP tuning file |
| `cameras/sc233hgs/ISP.md` | How to build libcamera for the SC233HGS and open the ISP picture |
| `cameras/gs23/TRIGGER.md` | How to solder the GS2.3 trigger and sync pads on the FPC and turn that option on |
| `DETAILS.md` | Chip id, lanes, link frequency, and the other numbers |

The kernel modules are GPL-2.0-only, the same license as the Linux kernel.

Tested on a Raspberry Pi 5 running Raspberry Pi OS 64-bit, kernel `6.18.50+rpt-rpi-2712`. `install.sh` builds against the kernel that is running, so the headers for that kernel have to be installed. The script tries to install them.
