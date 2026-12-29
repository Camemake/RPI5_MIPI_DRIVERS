#!/bin/bash
# Open the AR0234CS PiSP preview. Run this after install.sh ar0234cs, a reboot,
# and cameras/ar0234cs/install_isp.sh.
set -eu

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
CAM="$ROOT/cameras/ar0234cs"

if [ ! -f /usr/local/share/libcamera/ipa/rpi/pisp/ar0234cs.json ]; then
  echo "The AR0234CS tuning file is not installed."
  echo "Run:  bash cameras/ar0234cs/install_isp.sh"
  exit 1
fi

if [ ! -e /usr/local/lib/aarch64-linux-gnu/libcamera.so ]; then
  echo "The AR0234CS libcamera build is not installed in /usr/local."
  echo "Run:  bash cameras/ar0234cs/install_isp.sh"
  exit 1
fi

if ! dmesg | grep -i ar0234cs >/dev/null; then
  echo "The kernel has not reported ar0234cs."
  echo "Check the flex is in the CAM/DISP 0 connector, then run:"
  echo "  bash install.sh ar0234cs"
  echo "  sudo reboot"
  exit 1
fi

export LD_LIBRARY_PATH=/usr/local/lib/aarch64-linux-gnu${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}
export LIBCAMERA_IPA_MODULE_PATH=/usr/local/lib/aarch64-linux-gnu/libcamera/ipa
export LIBCAMERA_IPA_PROXY_PATH=/usr/local/libexec/libcamera

IP="$(hostname -I 2>/dev/null | awk '{print $1}')"
echo
echo "Leave this window open. The picture is at:"
echo "  http://${IP:-<pi-address>}:8090/"
echo
echo "Stop the preview with Ctrl+C."
echo
cd "$CAM"
exec python3 -u isp_live.py
