#include "MeshnologyW14Board.h"
#include "HWCDC.h"
#include <target.h>

void MeshnologyW14Board::powerOff() {
  enterDeepSleep(0);
}

void MeshnologyW14Board::enterDeepSleep(uint32_t secs, int pin_wake_btn) {
#ifdef DISPLAY_CLASS
  display.turnOff();
#endif
  radio_driver.powerOff();
  if (sensors.getLocationProvider() != NULL) {
    sensors.getLocationProvider()->stop();
  }
  Serial.flush();
  delay(50);

  digitalWrite(P_LORA_NSS, HIGH);

  esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);
  rtc_gpio_set_direction((gpio_num_t)P_LORA_DIO_1, RTC_GPIO_MODE_INPUT_ONLY);
  rtc_gpio_pulldown_en((gpio_num_t)P_LORA_DIO_1);
  rtc_gpio_hold_en((gpio_num_t)P_LORA_NSS);

  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);

  if (pin_wake_btn < 0) {
    esp_sleep_enable_ext1_wakeup((1ULL << P_LORA_DIO_1), ESP_EXT1_WAKEUP_ANY_HIGH);
  } else {
    esp_sleep_enable_ext1_wakeup((1ULL << P_LORA_DIO_1) | (1ULL << pin_wake_btn),
                                 ESP_EXT1_WAKEUP_ANY_HIGH);
  }

  if (secs > 0) {
    esp_sleep_enable_timer_wakeup(secs * 1000000ULL);
  }

  esp_deep_sleep_start();
}

bool MeshnologyW14Board::isExternalPowered() {
  /* ESP32-S3 USB-Serial/JTAG: host plugged ≈ VBUS present. */
  return HWCDC::isPlugged();
}

uint16_t MeshnologyW14Board::getBattMilliVolts() {
  return 0;
}
