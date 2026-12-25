# GS2.3 on the Raspberry Pi 5 ISP

The raw GS2.3 frame is 1920×1200 RAW10 RGGB. On a Raspberry Pi 5 that frame goes through PiSP: the Front End on the RP1 camera receiver, then the Back End on the BCM2712. The tuning file for that path is [gs23.json](gs23.json).

The packaged Raspberry Pi libcamera has no GS2.3 helper, so `rpicam-hello` still leaves this sensor off the camera list until the helper in this folder is built in. The steps below are the ones that produced the tuned picture.

## What the tuning file contains

`gs23.json` is a PiSP tuning file, version 2.0.

- Black level 15744, which is 246 DN in the 16-bit PiSP scale. The driver turns the on-sensor tone curve on, and that curve lifts the linear black of about 64 DN to about 246 DN
- Bayesian AWB, with the measured curve `0.5025, 0.4721` at 3500 K, 4000 K, and 5000 K
- One colour matrix, measured at 4000 K:

```
 2.11872  -0.52313  -0.59559
-0.53184   1.86405  -0.33221
-0.15186  -0.50591   1.65778
```

The driver writes `0x4502=0x04` so the on-sensor defective-pixel correction stays in bypass. That correction mixes neighbouring Bayer colours. With it on, red and blue come out almost the same and the ColorChecker cannot be tuned.

## Driver first

Install the kernel driver and reboot, the same way as the raw preview:

```bash
bash install.sh gs23
sudo reboot
```

After that reboot the driver has to report exposure, analogue gain, and vertical blanking. Libcamera uses those three controls. Check with:

```bash
v4l2-ctl -d /dev/v4l-subdev2 --list-ctrls
```

The subdevice number moves after a reboot. The GS2.3 node is the one whose controls include `exposure` and `analogue_gain`.

## Build libcamera with the GS2.3 helper

From the top of this repository:

```bash
bash cameras/gs23/install_isp.sh
```

That script clones `https://github.com/raspberrypi/libcamera.git` into `~/src/libcamera` if it is not already there, copies [cam_helper_gs23.cpp](cam_helper_gs23.cpp) into `src/ipa/rpi/cam_helper/`, adds that file to `meson.build`, and builds with:

```bash
meson setup build \
  -Dpipelines=rpi/pisp -Dipas=rpi/pisp -Dv4l2=false \
  -Dgstreamer=disabled -Dtest=false -Dlc-compliance=disabled \
  -Dcam=disabled -Dqcam=disabled -Ddocumentation=disabled \
  -Dpycamera=disabled -Dbuildtype=release
ninja -C build
sudo ninja -C build install
```

The install prefix is `/usr/local`. The packaged libraries in `/usr` stay in place. The script then copies `gs23.json` to `/usr/local/share/libcamera/ipa/rpi/pisp/gs23.json`.

The helper maps analogue gain with the sensor formula `code = 1024 - 1024 / gain`. Gain 1× is code 0. Gain 8× is code 896. Exposure is a line count. The gap between frame length and exposure is 50 lines.

## See the ISP picture

Stop the raw preview if it is running, then:

```bash
bash cameras/gs23/view_isp.sh
```

`view_isp.sh` points Picamera2 at the `/usr/local` libcamera:

```bash
export LD_LIBRARY_PATH=/usr/local/lib/aarch64-linux-gnu
export LIBCAMERA_IPA_MODULE_PATH=/usr/local/lib/aarch64-linux-gnu/libcamera/ipa
export LIBCAMERA_IPA_PROXY_PATH=/usr/local/libexec/libcamera
```

Open the address the script prints. The page is the 1920×1200 PiSP picture, 60 frames a second on the tested Pi.

The same environment is what `rpicam-hello` and `rpicam-still` need. With those three variables set:

```bash
rpicam-hello --list-cameras
```

lists `gs23 [1920x1200 10-bit RGGB]`. The mode is `SRGGB10_CSI2P`. Libcamera loads `/usr/local/share/libcamera/ipa/rpi/pisp/gs23.json`.

A still from that stack:

```bash
rpicam-still -o gs23.jpg --width 1920 --height 1200
```

## If libcamera does not see the camera

- `No cameras available` with the three variables unset means the process is still using the packaged libcamera. Set the variables, or use `view_isp.sh`.
- `No cameras available` with the variables set means the helper is not in the `/usr/local` IPA, or the kernel driver is the older build without exposure and gain. Rebuild with `install_isp.sh`, and reinstall the driver with `bash install.sh gs23` followed by a reboot.
- A picture whose red and blue patches look the same means `0x4502` is not `0x04`. The published register list writes `0x04`. Reinstall that driver and reboot.

The raw browser preview in [README.md](README.md) stays available. It does not use this tuning file.
