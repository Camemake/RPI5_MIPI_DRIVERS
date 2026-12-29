# SC233HGS on the Raspberry Pi 5 ISP

The raw SC233HGS frame is 1920×1200 RAW10 BGGR. On a Raspberry Pi 5 that frame goes through PiSP: the Front End on the RP1 camera receiver, then the Back End on the BCM2712. The tuning file for that path is [sc233hgs.json](sc233hgs.json).

The packaged Raspberry Pi libcamera has no SC233HGS helper, so `rpicam-hello` leaves this sensor off the camera list until the helper in this folder is built in. The steps below are the ones that produced the ISP picture.

## What the tuning file contains

`sc233hgs.json` is a PiSP tuning file, version 2.0. These are the values installed with the ISP picture on the tested Pi.

- Black level 4096, which is 64 DN in the 16-bit PiSP scale
- AWB with Bayesian search off, and the curve `0.687, 0.561` at 3500 K, 4000 K, and 5000 K. Libcamera reads those two numbers as the raw red and blue ratios. The gains are the reciprocals, about 1.456 and 1.783
- Colour shading tables held at 1.0. Luminance strength is 0
- One colour matrix at 4000 K, the identity:

```
 1  0  0
 0  1  0
 0  0  1
```

The driver asks the sensor for each frame. This cable has no separate sync wire. Stream start writes the mode list, then the exposure and gain controls, then the frame edge on `0x2100`.

## Driver first

Install the kernel driver and reboot, the same way as the raw preview:

```bash
bash install.sh sc233hgs
sudo reboot
```

The boot line is `dtoverlay=sc233hgs`.

After that reboot the driver has to report exposure and analogue gain. Libcamera uses those two controls. Check with:

```bash
v4l2-ctl -d /dev/v4l-subdev2 --list-ctrls
```

The subdevice number moves after a reboot. The SC233HGS node is the one whose controls include `exposure` and `analogue_gain`. Exposure is a line count, 4 to 3192, default 192. Analogue gain is the fine-gain code in `0x3e09`. Code `0x40` is 1×. Code `0xff` is about 4×.

The crystal on the module is the 27 MHz clock. Do not drive a clock into GPIO 35.

## Build libcamera with the SC233HGS helper

From the top of this repository:

```bash
bash cameras/sc233hgs/install_isp.sh
```

That script clones `https://github.com/raspberrypi/libcamera.git` into `~/src/libcamera` if it is not already there, copies [cam_helper_sc233hgs.cpp](cam_helper_sc233hgs.cpp) into `src/ipa/rpi/cam_helper/`, adds that file to `meson.build`, and builds with:

```bash
meson setup build \
  -Dpipelines=rpi/pisp -Dipas=rpi/pisp -Dv4l2=false \
  -Dgstreamer=disabled -Dtest=false -Dlc-compliance=disabled \
  -Dcam=disabled -Dqcam=disabled -Ddocumentation=disabled \
  -Dpycamera=disabled -Dbuildtype=release
ninja -C build
sudo ninja -C build install
```

The install prefix is `/usr/local`. The packaged libraries in `/usr` stay in place. The script then copies `sc233hgs.json` to `/usr/local/share/libcamera/ipa/rpi/pisp/sc233hgs.json`.

The helper maps analogue gain with `code = gain * 64`. Gain 1× is code 64. Gain 3.98× is code 255. Exposure is a line count. The gap between frame length and exposure is 8 lines.

## Replace only the tuning file

A later copy of `sc233hgs.json` does not need another libcamera build. Copy the file and restart the ISP preview:

```bash
sudo cp cameras/sc233hgs/sc233hgs.json /usr/local/share/libcamera/ipa/rpi/pisp/sc233hgs.json
```

Libcamera reads the tuning file when the camera starts. Stop the preview on port 8090, then start `view_isp.sh` again.

To confirm the installed curve and matrix:

```bash
python3 - << 'PY'
import json
path = "/usr/local/share/libcamera/ipa/rpi/pisp/sc233hgs.json"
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

The printed AWB curve has to be `0.687, 0.561`. The black level has to be 4096. The colour matrix has to be the identity.

## See the ISP picture

Stop the raw preview if it is running, then:

```bash
bash cameras/sc233hgs/view_isp.sh
```

`view_isp.sh` points Picamera2 at the `/usr/local` libcamera:

```bash
export LD_LIBRARY_PATH=/usr/local/lib/aarch64-linux-gnu
export LIBCAMERA_IPA_MODULE_PATH=/usr/local/lib/aarch64-linux-gnu/libcamera/ipa
export LIBCAMERA_IPA_PROXY_PATH=/usr/local/libexec/libcamera
```

Open the address the script prints. The page is the 1920×1200 PiSP picture, about 10 frames a second. The driver repeats the frame edge every 100 ms.

The same environment is what `rpicam-hello` and `rpicam-still` need. With those three variables set:

```bash
rpicam-hello --list-cameras
```

lists `sc233hgs [1920x1200 10-bit BGGR]`. The mode is `SBGGR10_CSI2P`. Libcamera loads `/usr/local/share/libcamera/ipa/rpi/pisp/sc233hgs.json`.

A still from that stack:

```bash
rpicam-still -o sc233hgs.jpg --width 1920 --height 1200
```

A raw DNG from Picamera2 has to be saved with `request.save_dng`. A `.dng` name passed to `capture_file` is not a format that saver knows.

## Frame rate

The driver repeats the `0x2100` frame edge every 100 ms, about 10 frames a second. Pixel rate is 216000000. Line length is 2250. Frame length is 3200. The link is 270 MHz, and the receiver logs `Using a link rate of 540 Mbps`.

## If libcamera does not see the camera

- `No cameras available` with the three variables unset means the process is still using the packaged libcamera. Set the variables, or use `view_isp.sh`.
- `No cameras available` with the variables set means the helper is not in the `/usr/local` IPA, or the kernel driver is the older build without analogue gain. Rebuild with `install_isp.sh`, and reinstall the driver with `bash install.sh sc233hgs` followed by a reboot.
- A still dark page after a raw capture means the camera pipeline needs a reboot before the ISP preview starts again. Reboot, then run `view_isp.sh`.
- `Wrong width or height` on the raw path means the media pads are still at the default size. The ISP preview sets those pads itself.

The raw browser preview in [README.md](README.md) stays available. It does not use this tuning file.
