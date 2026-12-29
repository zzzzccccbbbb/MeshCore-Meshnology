#pragma once

#include <Arduino.h>
#include <helpers/RefCountedDigitalPin.h>
#include <helpers/ESP32Board.h>
#include <driver/rtc_io.h>
#include "W15FactoryBootGate.h"
#include "w15_pins.h"

#ifndef ADC_MULTIPLIER
  /* Factory divider 100k/100k → ×2.0 */
  #define ADC_MULTIPLIER 2.0f
#endif

class MeshnologyW15Board : public ESP32Board {
  float adc_mult = ADC_MULTIPLIER;
  uint32_t _batt_filt_mv = 0;
  bool _batt_filt_ok = false;

public:
  RefCountedDigitalPin periph_power;

  MeshnologyW15Board() : periph_power(PIN_VEXT_EN, LOW) {}

  void begin() {
    /* Before rails/SPI: GPIO47 strap LOW → factory app (ota_1). */
    w15FactoryBootGate();

    ESP32Board::begin();
    periph_power.begin();
    periph_power.claim();  // keep OLED rail powered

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

  // Keep DIO1 ext1 wakeup; turn display/radio off first (impl in .cpp).
  void enterDeepSleep(uint32_t secs, int pin_wake_btn = -1);
  void powerOff() override;

  uint16_t getBattMilliVolts() override;
  bool isExternalPowered() override;

  bool setAdcMultiplier(float multiplier) override {
    adc_mult = (multiplier == 0.0f) ? ADC_MULTIPLIER : multiplier;
    return true;
  }
  float getAdcMultiplier() const override { return adc_mult; }

  const char *getManufacturerName() const override {
    return "Meshnology W15";
  }
};
