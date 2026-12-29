#!/bin/bash
# Build libcamera with the AR0234CS helper and install the PiSP tuning file.
# Usage, from the repository root:  bash cameras/ar0234cs/install_isp.sh
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
CAM="$ROOT/cameras/ar0234cs"
SRC="${LIBCAMERA_SRC:-$HOME/src/libcamera}"

if [ "$(uname -m)" != "aarch64" ]; then
  echo "Run this on the Raspberry Pi 5, not on a Windows or Mac computer."
  exit 1
fi

if [ ! -f "$CAM/ar0234cs.json" ] || [ ! -f "$CAM/cam_helper_ar0234cs.cpp" ]; then
  echo "ar0234cs.json or cam_helper_ar0234cs.cpp is missing from $CAM"
  exit 1
fi

echo "Installing the AR0234CS PiSP helper and tuning file"
echo "This will ask for your Raspberry Pi password."
echo

sudo apt-get update
sudo apt-get install -y git meson ninja-build pkg-config python3-yaml \
  python3-ply python3-jinja2 libyaml-dev libgnutls28-dev libboost-dev \
  python3-picamera2

mkdir -p "$(dirname "$SRC")"
if [ ! -d "$SRC/.git" ]; then
  git clone https://github.com/raspberrypi/libcamera.git "$SRC"
fi

cp "$CAM/cam_helper_ar0234cs.cpp" "$SRC/src/ipa/rpi/cam_helper/cam_helper_ar0234cs.cpp"

python3 - "$SRC/src/ipa/rpi/cam_helper/meson.build" << 'PY'
from pathlib import Path
import sys
path = Path(sys.argv[1])
text = path.read_text(encoding="utf-8")
needle = "    'cam_helper_ar0234cs.cpp',\n"
if needle not in text:
    mark = "    'cam_helper.cpp',\n"
    if mark not in text:
        raise SystemExit("cam_helper meson.build does not list cam_helper.cpp")
    text = text.replace(mark, mark + needle, 1)
    path.write_text(text, encoding="utf-8")
PY

if [ ! -d "$SRC/build" ]; then
  meson setup "$SRC/build" "$SRC" \
    -Dpipelines=rpi/pisp -Dipas=rpi/pisp -Dv4l2=false \
    -Dgstreamer=disabled -Dtest=false -Dlc-compliance=disabled \
    -Dcam=disabled -Dqcam=disabled -Ddocumentation=disabled \
    -Dpycamera=disabled -Dbuildtype=release
else
  meson setup --reconfigure "$SRC/build" "$SRC" \
    -Dpipelines=rpi/pisp -Dipas=rpi/pisp -Dv4l2=false \
    -Dgstreamer=disabled -Dtest=false -Dlc-compliance=disabled \
    -Dcam=disabled -Dqcam=disabled -Ddocumentation=disabled \
    -Dpycamera=disabled -Dbuildtype=release
fi

ninja -C "$SRC/build"
sudo ninja -C "$SRC/build" install
sudo mkdir -p /usr/local/share/libcamera/ipa/rpi/pisp
sudo cp "$CAM/ar0234cs.json" /usr/local/share/libcamera/ipa/rpi/pisp/ar0234cs.json

echo
echo "Installed. The packaged libcamera is unchanged."
echo "The AR0234CS ISP picture uses the copy in /usr/local."
echo
echo "Stop any preview on port 8090, then run:"
echo "  bash cameras/ar0234cs/view_isp.sh"
echo "Then open http://<the-pi-address>:8090/ in a browser on the same network."
