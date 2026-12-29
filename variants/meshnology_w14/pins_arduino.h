#ifndef Pins_Arduino_h
#define Pins_Arduino_h

#include <stdint.h>

static const uint8_t LED_BUILTIN = -1;
#define BUILTIN_LED  LED_BUILTIN
#define LED_BUILTIN LED_BUILTIN

static const uint8_t TX = 43;
static const uint8_t RX = 44;

/* OLED I2C (board_pins.h) */
static const uint8_t SDA = 18;
static const uint8_t SCL = 17;

/* SX1262 SPI (board_pins.h) */
static const uint8_t SS    = 13;
static const uint8_t MOSI  = 10;
static const uint8_t MISO  = 11;
static const uint8_t SCK   = 12;

#endif /* Pins_Arduino_h */
