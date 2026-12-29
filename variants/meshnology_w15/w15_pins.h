#pragma once

/*
 * Meshnology W15 (AM36-FN) — pins from factory ~/esp32/w15/w15
 * (lr20xx_hal.h / esp_port).
 */

#ifndef PIN_BOARD_SDA
  #define PIN_BOARD_SDA 5
#endif
#ifndef PIN_BOARD_SCL
  #define PIN_BOARD_SCL 4
#endif
#ifndef PIN_OLED_RESET
  #define PIN_OLED_RESET -1
#endif

#ifndef PIN_VEXT_EN
  #define PIN_VEXT_EN 45  /* OLED rail, active-low */
#endif

#ifndef PIN_USER_BTN
  #define PIN_USER_BTN 0  /* BOOT */
#endif

#ifndef PIN_VBAT_READ
  #define PIN_VBAT_READ 8
#endif

/* Factory strap: floating/HIGH = MeshCore; pull to GND at power-on = factory (ota_1). */
#ifndef PIN_FACTORY_STRAP
  #define PIN_FACTORY_STRAP 47
#endif

#ifndef PIN_NEOPIXEL
  #define PIN_NEOPIXEL 48  /* factory TZH1010; unused by MeshCore UI */
#endif

#ifndef P_LORA_SCLK
  #define P_LORA_SCLK 40
#endif
#ifndef P_LORA_MOSI
  #define P_LORA_MOSI 41
#endif
#ifndef P_LORA_MISO
  #define P_LORA_MISO 42
#endif
#ifndef P_LORA_NSS
  #define P_LORA_NSS 39
#endif
#ifndef P_LORA_RESET
  #define P_LORA_RESET 38
#endif
#ifndef P_LORA_BUSY
  #define P_LORA_BUSY 17
#endif
#ifndef P_LORA_DIO_1
  #define P_LORA_DIO_1 21
#endif
