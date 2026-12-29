#pragma once

/*
 * Meshnology W14 — pins from factory ~/esp32/w14/w14/components/esp_port/board_pins.h
 * (README pin table is stale; prefer board_pins.h.)
 *
 * NOTE: OLED RST and LoRa RST currently share GPIO15 on this revision.
 */

#ifndef PIN_BOARD_SDA
  #define PIN_BOARD_SDA 18
#endif
#ifndef PIN_BOARD_SCL
  #define PIN_BOARD_SCL 17
#endif
#ifndef PIN_OLED_RESET
  #define PIN_OLED_RESET 15
#endif

#ifndef PIN_USER_BTN
  #define PIN_USER_BTN 38
#endif

#ifndef PIN_BUZZER
  #define PIN_BUZZER 46
#endif

#ifndef PIN_NEOPIXEL
  #define PIN_NEOPIXEL 48
#endif

#ifndef P_LORA_SCLK
  #define P_LORA_SCLK 12
#endif
#ifndef P_LORA_MOSI
  #define P_LORA_MOSI 10
#endif
#ifndef P_LORA_MISO
  #define P_LORA_MISO 11
#endif
#ifndef P_LORA_NSS
  #define P_LORA_NSS 13
#endif
#ifndef P_LORA_RESET
  #define P_LORA_RESET 15
#endif
#ifndef P_LORA_DIO_1
  #define P_LORA_DIO_1 14
#endif
#ifndef P_LORA_BUSY
  #define P_LORA_BUSY 9
#endif
