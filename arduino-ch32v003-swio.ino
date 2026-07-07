// CH32V003 SWIO interface for the Arduino Pro Micro (ATmega32U4).
//
// The 32U4 has native USB, so the host protocol runs over the USB CDC
// serial port (`Serial`) rather than the hardware USART. The SWIO
// bit-banging lives in swio.c and is unchanged from the bare-metal build.
//
// Wiring (Pro Micro silkscreen labels):
//   pin 8 (PB4) -> CH32V003 SWIO  (a 1k series resistor is advised)
//   pin 9 (PB5) -> switches power to the target
//
// Talk to it with minichlink's ardulink backend:
//   minichlink -c /dev/cu.usbmodemXXXX ...

#include <avr/io.h>
#include "swio.h"

// Target power switch on PB5 (Pro Micro pin 9).
#define TARGET_POWER_PORT  PORTB
#define TARGET_POWER_DDR   DDRB
#define TARGET_POWER_BIT   5

static void target_power(int on) {
    if (on)
        TARGET_POWER_PORT |= _BV(TARGET_POWER_BIT);
    else
        TARGET_POWER_PORT &= ~_BV(TARGET_POWER_BIT);
}

#define PROTOCOL_START     '!'
#define PROTOCOL_ACK       '+'
#define PROTOCOL_TEST      '?'
#define PROTOCOL_POWER_ON  'p'
#define PROTOCOL_POWER_OFF 'P'
#define PROTOCOL_WRITE_REG 'w'
#define PROTOCOL_READ_REG  'r'

// Blocking single-byte read from USB CDC. Interrupts stay enabled: the USB
// stack is interrupt-driven and must run to fill the receive buffer.
static uint8_t read_byte() {
    int c;
    while ((c = Serial.read()) < 0)
        ;
    return (uint8_t)c;
}

static uint32_t read_u32() {
    uint32_t v;
    v  = (uint32_t)read_byte();
    v |= (uint32_t)read_byte() << 8;
    v |= (uint32_t)read_byte() << 16;
    v |= (uint32_t)read_byte() << 24;
    return v;
}

static void write_u32(uint32_t v) {
    Serial.write((uint8_t)(v & 0xff));
    Serial.write((uint8_t)((v >> 8) & 0xff));
    Serial.write((uint8_t)((v >> 16) & 0xff));
    Serial.write((uint8_t)((v >> 24) & 0xff));
}

void setup() {
    // Make the target power pin an output (starts low = target off).
    TARGET_POWER_DDR |= _BV(TARGET_POWER_BIT);

    Serial.begin(115200); // baud is ignored over USB CDC, kept for parity
    swio_init();

    Serial.write(PROTOCOL_START);
}

void loop() {
    uint8_t reg;
    uint32_t val;

    switch (read_byte()) {
        case PROTOCOL_TEST:
            Serial.write(PROTOCOL_ACK);
            break;
        case PROTOCOL_POWER_ON:
            target_power(1);
            Serial.write(PROTOCOL_ACK);
            break;
        case PROTOCOL_POWER_OFF:
            target_power(0);
            Serial.write(PROTOCOL_ACK);
            break;
        case PROTOCOL_WRITE_REG:
            reg = read_byte();
            val = read_u32();
            // The SWIO transfer is cycle-timed; keep the USB timer/serial
            // interrupts from stretching a bit. ~25us, well within USB slack.
            noInterrupts();
            swio_write_reg(reg, val);
            interrupts();
            Serial.write(PROTOCOL_ACK);
            break;
        case PROTOCOL_READ_REG:
            reg = read_byte();
            noInterrupts();
            val = swio_read_reg(reg);
            interrupts();
            write_u32(val);
            break;
    }
}
