#!/bin/sh
# Flash the SWIO adapter firmware onto the Pro Micro (ATmega32U4).
# Pass the port as $1, or let it auto-detect the first usbmodem device.
set -e

FQBN="${FQBN:-arduino:avr:leonardo}"
PORT="${1:-$(ls /dev/cu.usbmodem* 2>/dev/null | head -n1)}"

if [ -z "$PORT" ]; then
    echo "No /dev/cu.usbmodem* port found. Plug in the Pro Micro, or pass the port:" >&2
    echo "  ./flash.sh /dev/cu.usbmodemXXXX" >&2
    exit 1
fi

echo "Compiling..."
arduino-cli compile --fqbn "$FQBN" .

echo "Uploading to $PORT..."
# Pro Micro upload: arduino-cli triggers the 1200-baud reset into the
# bootloader. If it fails, double-tap RST (or bridge RST->GND twice) and
# re-run within a couple of seconds.
arduino-cli upload --fqbn "$FQBN" -p "$PORT" .
