#pragma once

#include <Arduino.h>
#include <helpers/ESP32Board.h>
#include <driver/rtc_io.h>
#include "W14FactoryBootGate.h"
#include "w14_pins.h"

class MeshnologyW14Board : public ESP32Board {
public:
  void begin() {
    /* Before rails/SPI: long-press USER → factory app (ota_1). */
    w14FactoryBootGate();

    ESP32Board::begin();

    /* Shared OLED/LoRa RST: hold high idle so neither stays reset. */
#if PIN_OLED_RESET >= 0
    pinMode(PIN_OLED_RESET, OUTPUT);
    digitalWrite(PIN_OLED_RESET, HIGH);
#endif

#ifdef PIN_BUZZER
    pinMode(PIN_BUZZER, OUTPUT);
    digitalWrite(PIN_BUZZER, LOW);
#endif

    esp_reset_reason_t reason = esp_reset_reason();
    if (reason == ESP_RST_DEEPSLEEP) {
      long wakeup_source = esp_sleep_get_ext1_wakeup_status();
      if (wakeup_source & (1ULL << P_LORA_DIO_1)) {
        startup_reason = BD_STARTUP_RX_PACKET;
      }

      rtc_gpio_hold_dis((gpio_num_t)P_LORA_NSS);
      rtc_gpio_deinit((gpio_num_t)P_LORA_DIO_1);
    }
  }

  /* Turn display/radio off first (impl in .cpp) so UI does not freeze on hibernating. */
  void enterDeepSleep(uint32_t secs, int pin_wake_btn = -1);
  void powerOff() override;

  /* No battery ADC on W14 factory board. */
  uint16_t getBattMilliVolts() override;
  bool isExternalPowered() override;

  const char *getManufacturerName() const override {
    return "Meshnology W14";
  }
};
