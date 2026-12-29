#!/bin/bash
# Open the SC233HGS PiSP preview. Run this after install.sh sc233hgs, a reboot,
# and cameras/sc233hgs/install_isp.sh.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
CAM="$ROOT/cameras/sc233hgs"

if [ ! -f /usr/local/share/libcamera/ipa/rpi/pisp/sc233hgs.json ]; then
  echo "The SC233HGS tuning file is not installed."
  echo "Run:  bash cameras/sc233hgs/install_isp.sh"
  exit 1
fi

if [ ! -e /usr/local/lib/aarch64-linux-gnu/libcamera.so ]; then
  echo "The SC233HGS libcamera build is not installed in /usr/local."
  echo "Run:  bash cameras/sc233hgs/install_isp.sh"
  exit 1
fi

if ! dmesg | grep -q sc233hgs; then
  echo "The kernel has not reported sc233hgs."
  echo "Check the flex is in the CAM/DISP 0 connector, then run:"
  echo "  bash install.sh sc233hgs"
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
