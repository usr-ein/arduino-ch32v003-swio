# Arduino Pro Micro (ATmega32U4) build via arduino-cli.
# The Pro Micro is bootloader-compatible with the Leonardo, so the stock
# arduino:avr core is enough — no extra board package required.

FQBN ?= arduino:avr:leonardo
PORT ?= $(shell ls /dev/cu.usbmodem* 2>/dev/null | head -n1)

all: compile

deps:
	arduino-cli core update-index
	arduino-cli core install arduino:avr

compile:
	arduino-cli compile --fqbn $(FQBN) .

upload: compile
	arduino-cli upload --fqbn $(FQBN) -p $(PORT) .

clean:
	rm -rf build

.PHONY: all deps compile upload clean
