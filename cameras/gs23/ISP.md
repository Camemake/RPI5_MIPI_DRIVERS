# GS2.3 on the Raspberry Pi 5 ISP

The raw GS2.3 frame is 1920×1200 RAW10 RGGB. On a Raspberry Pi 5 that frame goes through PiSP: the Front End on the RP1 camera receiver, then the Back End on the BCM2712. The tuning file for that path is [gs23.json](gs23.json).

The packaged Raspberry Pi libcamera has no GS2.3 helper, so `rpicam-hello` leaves this sensor off the camera list until the helper in this folder is built in. The steps below are the ones that produced the tuned picture.

## What the tuning file contains

`gs23.json` is a PiSP tuning file, version 2.0. These are the values that matched the ColorChecker picture on the tested Pi, then the gray chart and the background.

- Black level 15744, which is 246 DN in the 16-bit PiSP scale. The driver turns the on-sensor tone curve on, and that curve lifts the linear black of about 64 DN to about 246 DN. Red, green, and blue use separate floors: red 15744, green 16380, blue 15840. Those floors keep the ColorChecker gray row closer to neutral from the light patches through the dark patches
- Bayesian AWB, with the measured curve `0.5718, 0.6383` at 3500 K, 4000 K, and 5000 K. Libcamera reads those two numbers as the raw red and blue ratios. The gains are the reciprocals, about 1.749 and 1.567
- Colour shading tables, 32 by 32, at 4000 K. The chart is the reference. The tables add red and blue toward the bottom of the frame, where the background was greener than the chart. Luminance strength is 0, so the tables change colour only
- Exposure target `y_target` 0.24 at low light, 0.25 at 1000 lux, and 0.26 at 10000 lux
- One colour matrix, measured at 4000 K:

```
 1.85554  -0.81844  -0.03710
-0.36958   1.42534  -0.05577
 0.09021  -1.01676   1.92654
```

The earlier curve `0.5025, 0.4721` and the earlier matrix belonged to the linear raw frame. After the tone curve is on, those values leave the gray patches magenta and the lamp pink. The curve `0.543, 0.6289` with green floor 16529 and blue floor 15161 is the previous HDR tune. Use the values in this file with the HDR curve on.

The driver writes `0x4502=0x04` so the on-sensor defective-pixel correction stays in bypass. That correction mixes neighbouring Bayer colours. With it on, red and blue come out almost the same and the ColorChecker cannot be tuned.

## HDR curve

The tone curve is the HDR path. Stream start unlocks the curve page and turns the curve on:

```bash
i2ctransfer -f -y 10 w3@0x30 0x4a 0x00 0x00
i2ctransfer -f -y 10 w3@0x30 0x4a 0x02 0x01
```

`0x4a00` bit 0 is the page lock. 0 unlocks the page. `0x4a02=0x01` turns the curve on. `0x4a02=0x00` leaves the raw frame linear. A stream restart locks the page again, and the mode list does not write it, so the driver writes both registers after the mode list.

With the curve on, read the two registers back:

```bash
i2ctransfer -f -y 10 w2@0x30 0x4a 0x00 r1@0x30
i2ctransfer -f -y 10 w2@0x30 0x4a 0x02 r1@0x30
```

The first read is `0x00`. The second read is `0x01`. The curve points and the rest of the register map are in [REGISTERS.md](REGISTERS.md).

## Driver first

Install the kernel driver and reboot, the same way as the raw preview:

```bash
bash install.sh gs23
sudo reboot
```

The default boot line is `dtoverlay=gs23`. That mode is free-running. Leave it there unless the trigger and sync pads are soldered. The wiring is in [TRIGGER.md](TRIGGER.md).

After that reboot the driver has to report exposure, analogue gain, and vertical blanking. Libcamera uses those three controls. Check with:

```bash
v4l2-ctl -d /dev/v4l-subdev2 --list-ctrls
```

The subdevice number moves after a reboot. The GS2.3 node is the one whose controls include `exposure` and `analogue_gain`.

GPIO 34 is the reset, active low. The chip answers only while that pin is high. Do not drive GPIO 35. The crystal on the module is the 27 MHz clock.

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

## Replace only the tuning file

A later copy of `gs23.json` does not need another libcamera build. Copy the file and restart the ISP preview:

```bash
sudo cp cameras/gs23/gs23.json /usr/local/share/libcamera/ipa/rpi/pisp/gs23.json
```

Libcamera reads the tuning file when the camera starts. Stop the preview on port 8090, then start `view_isp.sh` again.

To confirm the installed curve and matrix:

```bash
python3 - << 'PY'
import json
path = "/usr/local/share/libcamera/ipa/rpi/pisp/gs23.json"
data = json.load(open(path))
for block in data["algorithms"]:
    if "rpi.black_level" in block:
        print("black", block["rpi.black_level"])
    if "rpi.awb" in block:
        print("awb", block["rpi.awb"]["ct_curve"])
    if "rpi.alsc" in block:
        print("alsc", len(block["rpi.alsc"]["calibrations_Cr"][0]["table"]))
    if "rpi.ccm" in block:
        print("ccm", block["rpi.ccm"]["ccms"][0]["ccm"])
PY
```

The printed AWB curve has to be `0.5718, 0.6383`. The black levels have to be 15744, 15744, 16380, and 15840. The shading tables have to hold 1024 values.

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

Open the address the script prints. The page is the 1920×1200 PiSP picture. On the tested Pi the raw preview has 10, 20, 30, and 60 fps buttons. Frame length 2222 is 60 frames a second. Frame length 13333 is 10 frames a second.

The same environment is what `rpicam-hello` and `rpicam-still` need. With those three variables set:

```bash
rpicam-hello --list-cameras
```

lists `gs23 [1920x1200 10-bit RGGB]`. The mode is `SRGGB10_CSI2P`. Libcamera loads `/usr/local/share/libcamera/ipa/rpi/pisp/gs23.json`.

A still from that stack:

```bash
rpicam-still -o gs23.jpg --width 1920 --height 1200
```

A raw DNG from Picamera2 has to be saved with `request.save_dng`. A `.dng` name passed to `capture_file` is not a format that saver knows.

## Frame rate

The driver default frame length is 2222, 60 frames a second. Vertical blanking selects the rate:

| Rate | Frame length |
| --- | --- |
| 60 fps | 2222 |
| 30 fps | 4444 |
| 20 fps | 6666 |
| 10 fps | 13333 |

Pixel rate is 293333333. Line length is 2200. The link is 405 MHz, and the receiver logs `Using a link rate of 810 Mbps`.

## If libcamera does not see the camera

- `No cameras available` with the three variables unset means the process is still using the packaged libcamera. Set the variables, or use `view_isp.sh`.
- `No cameras available` with the variables set means the helper is not in the `/usr/local` IPA, or the kernel driver is the older build without exposure and gain. Rebuild with `install_isp.sh`, and reinstall the driver with `bash install.sh gs23` followed by a reboot.
- A picture whose red and blue patches look the same means `0x4502` is not `0x04`. The published register list writes `0x04`. Reinstall that driver and reboot.
- A magenta lamp and lavender gray patches mean the tuning file is still the linear curve, or the tone curve is off. Check `0x4a02` and the AWB curve printed above.
- A still preview after `dtoverlay=gs23,trigger` means the sensor is waiting for a trigger pulse. Use the free-running boot line until the pads are soldered.

The raw browser preview in [README.md](README.md) stays available. It does not use this tuning file.
