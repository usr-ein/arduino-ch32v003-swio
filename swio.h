#ifndef SWIO_H
#define SWIO_H
#include <avr/io.h>
#include <util/delay.h>

// SWIO on PB4 (Pro Micro pin 8).
#define SWIO_DDR  DDRB
#define SWIO_PORT PORTB
#define SWIO_PIN  PINB
#define SWIO_BIT  4

#ifdef __cplusplus
extern "C" {
#endif

void swio_init();
void swio_write_reg(uint8_t addr, uint32_t val);
uint32_t swio_read_reg(uint8_t addr);

#ifdef __cplusplus
}
#endif

#endif
