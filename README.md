CH32V003 Arduino SWIO interface (Pro Micro)
===========================================

A very simple SWIO (single-wire debug) interface for the CH32V003
microcontroller, turning a spare Arduino into a programmer you can drive
with `minichlink`'s `ardulink` backend.

This branch targets the **Arduino Pro Micro (ATmega32U4, 5V/16MHz)** and is
set up for **macOS**. The 32U4 has native USB, so the host protocol runs over
the board's USB CDC serial port — no separate USB-to-serial chip, and no
dedicated CH32 programmer required.

> The original Arduino Uno (ATmega328P) version lives in this repo's git
> history if you need it.


Connections
-----------

Wiring is simple (labels are the Pro Micro silkscreen pin numbers):

*   **pin 8** (`PB4`) goes to the SWIO pin of the CH32V003.

    A 1k resistor in series is advised to prevent overcurrent, because a bus
    conflict is intentionally created as part of the RX logic. It works
    without it, but the resistor is cheap insurance.

*   **pin 9** (`PB5`) switches power to the target.

    Wire it to the CH32V003's VDD. With no external devices attached, the
    target's current draw is low enough to be sourced directly from the GPIO.

*   **GND** of the Pro Micro to **GND** of the CH32V003.

The `p`/`P` commands power-cycle the target through pin 9, which is how the
adapter gets the chip into a known state (there is no separate reset line).


Building and flashing the Pro Micro
-----------------------------------

You need [`arduino-cli`](https://arduino.github.io/arduino-cli/):

```sh
brew install arduino-cli
make deps          # installs the arduino:avr core (one-time)
```

Then compile and upload (auto-detects the first `/dev/cu.usbmodem*`):

```sh
./flash.sh
# or target a specific port:
./flash.sh /dev/cu.usbmodemXXXX
```

The Pro Micro is bootloader-compatible with the Arduino Leonardo, so the
stock `arduino:avr` core is all you need (`FQBN=arduino:avr:leonardo`).

**If the upload fails to find the bootloader**, quickly double-tap the RST
button (or bridge RST to GND twice) and re-run within a couple of seconds —
this forces the Pro Micro into its bootloader, which enumerates as a
*different* `usbmodem` port for ~8 seconds.


Flashing a CH32V003 with it
---------------------------

Build `minichlink` from the parent `ch32fun` repo, then point it at the
Pro Micro's serial port. A non-`0x` `-c` argument auto-selects `ardulink`:

```sh
# from ../minichlink
minichlink -c /dev/cu.usbmodemXXXX -w your_firmware.bin flash -b
```

`ls /dev/cu.*` to find the port. You can also set `MINICHLINK_SERIAL` in the
environment instead of passing `-c`.


Protocol
--------

The protocol runs over the USB CDC serial link at 8N1 (the 115200 baud
setting is nominal — baud is irrelevant over native USB).

On startup a `!` character is emitted. Because the Pro Micro's sketch starts
when USB enumerates (before the host opens the port), that byte is usually
missed — so `ardulink` also syncs by sending `?` and accepting the `+` reply.

Most commands produce a `+` character to acknowledge execution. When
arguments are required, they follow the command byte as raw bytes.

* `?` - Test communication.
    * Arguments: none
    * Response: `+`

* `p` - Target power on.
    * Arguments: none
    * Response: `+`

* `P` - Target power off.
    * Arguments: none
    * Response: `+`

* `w` - Write target's debug register.
    * Arguments:
        * `1 byte` - debug register number (`0x00` ... `0x7f`)
        * `4 bytes` - value (LSB-first 32-bit int)
    * Response: `+`

* `r` - Read target's debug register.
    * Arguments:
        * `1 byte` - debug register number (`0x00` ... `0x7f`)
    * Response:
        * `4 bytes` - contents of the register (LSB-first).


Notes on the 32U4 port
----------------------

* SWIO moved from `PB0` (Uno) to `PB4`, because `PB0` is the RX LED on the
  Pro Micro and isn't broken out. Power moved `PB1` -> `PB5`. The silkscreen
  labels (8 and 9) are unchanged from the Uno wiring.
* Serial moved from the hardware USART to USB CDC (`Serial`) — on the 32U4
  the USART pins are *not* wired to the USB cable.
* The cycle-timed SWIO transfers run with interrupts briefly disabled so the
  USB/timer interrupts can't stretch a bit.
