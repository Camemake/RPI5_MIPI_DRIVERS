#!/bin/bash
# Pulse the GS2.3 trigger pin or the sync pin.
# Usage: bash cameras/gs23/trigger.sh trigger
#        bash cameras/gs23/trigger.sh sync
set -euo pipefail

WHAT="${1:-}"
DEV=/sys/bus/i2c/devices/10-0030

if [ "$WHAT" != "trigger" ] && [ "$WHAT" != "sync" ]; then
  echo "Use: bash cameras/gs23/trigger.sh trigger"
  echo "  or bash cameras/gs23/trigger.sh sync"
  exit 1
fi

if [ ! -e "$DEV/$WHAT" ]; then
  echo "The trigger option is not on."
  echo "Solder the FPC pads in cameras/gs23/TRIGGER.md, set dtoverlay=gs23,trigger, and reboot."
  exit 1
fi

echo 1 | sudo tee "$DEV/$WHAT" >/dev/null
echo "Pulsed $WHAT"
