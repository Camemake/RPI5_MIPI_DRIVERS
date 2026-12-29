# AR0234CS on the Raspberry Pi 5 ISP

The raw AR0234CS frame is 1920×1200 RAW10 GRBG. On a Raspberry Pi 5 that frame goes through PiSP: the Front End on the RP1 camera receiver, then the Back End on the BCM2712. The tuning file for that path is [ar0234cs.json](ar0234cs.json).

The packaged Raspberry Pi libcamera has no AR0234CS helper, so `rpicam-hello` leaves this sensor off the camera list until the helper in this folder is built in. The steps below are the ones that produced the ISP picture.

## What the tuning file contains

`ar0234cs.json` is a PiSP tuning file, version 2.0. These are the values installed with the ISP picture on the tested Pi.

- Black level 4096, which is 64 DN in the 16-bit PiSP scale
- Bayesian AWB on, with the curve `0.50, 0.50` at 3500 K, 4000 K, and 5000 K. Libcamera reads those two numbers as the raw red and blue ratios. The gains are the reciprocals, both 2.0
- Colour shading tables held at 1.0. Luminance strength is 0
- One colour matrix at 4000 K, the identity:

```
 1  0  0
 0  1  0
 0  0  1
```

The driver writes the 1920×1200 mode list, then the exposure and gain controls, then stream on `0x301a=0x205c`.

## Driver first

Install the kernel driver and reboot, the same way as the raw preview:

```bash
bash install.sh ar0234cs
sudo reboot
```

The boot line is `dtoverlay=ar0234cs`.

After that reboot the driver has to report exposure and analogue gain. Libcamera uses those two controls. Check with:

```bash
v4l2-ctl -d /dev/v4l-subdev2 --list-ctrls
```

The subdevice number moves after a reboot. The AR0234CS node is the one whose controls include `exposure` and `analogue_gain`. Exposure is a line count, 1 to 1140, default 732. Analogue gain is the coarse/fine code in `0x3060`. Code `0x0e` is 1.875×. Code `0x40` is 16×. The gain is `(1 << coarse) * (1 + fine/16)`, with coarse in bits `[6:4]` and fine in bits `[3:0]`.

The crystal on the module is the 27 MHz clock. The overlay still names `cam0_clk` at 27000000 so the driver can record that rate.

## Build libcamera with the AR0234CS helper

From the top of this repository:

```bash
bash cameras/ar0234cs/install_isp.sh
```

That script clones `https://github.com/raspberrypi/libcamera.git` into `~/src/libcamera` if it is not already there, copies [cam_helper_ar0234cs.cpp](cam_helper_ar0234cs.cpp) into `src/ipa/rpi/cam_helper/`, adds that file to `meson.build`, and builds with:

```bash
meson setup build \
  -Dpipelines=rpi/pisp -Dipas=rpi/pisp -Dv4l2=false \
  -Dgstreamer=disabled -Dtest=false -Dlc-compliance=disabled \
  -Dcam=disabled -Dqcam=disabled -Ddocumentation=disabled \
  -Dpycamera=disabled -Dbuildtype=release
ninja -C build
sudo ninja -C build install
```

The install prefix is `/usr/local`. The packaged libraries in `/usr` stay in place. The script then copies `ar0234cs.json` to `/usr/local/share/libcamera/ipa/rpi/pisp/ar0234cs.json`.

The helper maps analogue gain with the same coarse/fine formula as `0x3060`. Gain 1× is code 0. Gain 1.875× is code `0x0e`. Gain 16× is code `0x40`. Exposure is a line count. The gap between frame length and exposure is 8 lines.

## Replace only the tuning file

A later copy of `ar0234cs.json` does not need another libcamera build. Copy the file and restart the ISP preview:

```bash
sudo cp cameras/ar0234cs/ar0234cs.json /usr/local/share/libcamera/ipa/rpi/pisp/ar0234cs.json
```

Libcamera reads the tuning file when the camera starts. Stop the preview on port 8090, then start `view_isp.sh` again.

To confirm the installed curve and matrix:

```bash
python3 - << 'PY'
import json
path = "/usr/local/share/libcamera/ipa/rpi/pisp/ar0234cs.json"
data = json.load(open(path))
for block in data["algorithms"]:
    if "rpi.black_level" in block:
        print("black", block["rpi.black_level"])
    if "rpi.awb" in block:
        print("awb", block["rpi.awb"]["ct_curve"])
    if "rpi.ccm" in block:
        print("ccm", block["rpi.ccm"]["ccms"][0]["ccm"])
PY
```

The printed AWB curve has to be `0.50, 0.50`. The black level has to be 4096. The colour matrix has to be the identity.

## See the ISP picture

Stop the raw preview if it is running, then:

```bash
bash cameras/ar0234cs/view_isp.sh
```

`view_isp.sh` points Picamera2 at the `/usr/local` libcamera:

```bash
export LD_LIBRARY_PATH=/usr/local/lib/aarch64-linux-gnu
export LIBCAMERA_IPA_MODULE_PATH=/usr/local/lib/aarch64-linux-gnu/libcamera/ipa
export LIBCAMERA_IPA_PROXY_PATH=/usr/local/libexec/libcamera
```

Open the address the script prints. The page is the 1920×1200 PiSP picture, about 60 frames a second. Libcamera selected `1920x1200-SGRBG10_1X10/RAW` and the CFE format `PC1G`.

The same environment is what `rpicam-hello` and `rpicam-still` need. With those three variables set:

```bash
rpicam-hello --list-cameras
```

lists the AR0234CS. Libcamera loads `/usr/local/share/libcamera/ipa/rpi/pisp/ar0234cs.json`.

A still from that stack:

```bash
rpicam-still -o ar0234cs.jpg --width 1920 --height 1200
```

A raw DNG from Picamera2 has to be saved with `request.save_dng`. A `.dng` name passed to `capture_file` is not a format that saver knows.

## Frame rate

Pixel rate is 202500000. Horizontal blank is 1194, so the line length libcamera uses is 3114. Frame length is 1220. Vertical blank is 20. The link is 506.25 MHz, and the receiver logs `Using a link rate of 1012 Mbps`. Register `0x300c=0x0264` is 612. That value is not the pixel line length. The ISP page ran about 60 frames a second.

## If libcamera does not see the camera

- `No cameras available` with the three variables unset means the process is still using the packaged libcamera. Set the variables, or use `view_isp.sh`.
- `No cameras available` with the variables set means the helper is not in the `/usr/local` IPA, or the kernel driver is the older build without analogue gain. Rebuild with `install_isp.sh`, and reinstall the driver with `bash install.sh ar0234cs` followed by a reboot.
- A still dark page after a raw capture means the camera pipeline needs a reboot before the ISP preview starts again. Reboot, then run `view_isp.sh`. Start the ISP preview first after that reboot.
- `Wrong width or height` on the raw path means the media pads are still at the default size. The ISP preview sets those pads itself.

The raw browser preview in [README.md](README.md) stays available. It does not use this tuning file.
