#include "MeshnologyW15Board.h"
#include "HWCDC.h"
#include <target.h>

#ifndef W15_BATT_SAMPLES
  #define W15_BATT_SAMPLES 16
#endif
#ifndef W15_BATT_SPIKE_MV
  #define W15_BATT_SPIKE_MV 800
#endif

void MeshnologyW15Board::powerOff() {
  enterDeepSleep(0);
}

void MeshnologyW15Board::enterDeepSleep(uint32_t secs, int pin_wake_btn) {
  /* Blank OLED before cutting VEXT so UI does not freeze on "hibernating...". */
#ifdef DISPLAY_CLASS
  display.turnOff();
#endif

  radio_driver.powerOff();

  if (sensors.getLocationProvider() != NULL) {
    sensors.getLocationProvider()->stop();
  }

  Serial.flush();
  delay(50);

  periph_power.release();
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

bool MeshnologyW15Board::isExternalPowered() {
  /* ESP32-S3 USB-Serial/JTAG: host plugged ≈ VBUS present (same as M19). */
  return HWCDC::isPlugged();
}

uint16_t MeshnologyW15Board::getBattMilliVolts() {
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);

  uint32_t pin_mv_sum = 0;
  for (int i = 0; i < W15_BATT_SAMPLES; i++) {
    pin_mv_sum += (uint32_t)analogReadMilliVolts(PIN_VBAT_READ);
  }

  uint32_t pin_mv = pin_mv_sum / W15_BATT_SAMPLES;
  /* Factory divider 100k/100k → ADC_MULTIPLIER 2.0 */
  uint32_t mv = (uint32_t)((float)pin_mv * adc_mult);

  /* EMA + spike reject (same idea as M19 / factory). */
  if (!_batt_filt_ok || _batt_filt_mv == 0) {
    _batt_filt_mv = mv;
    _batt_filt_ok = true;
  } else {
    int32_t d = (int32_t)mv - (int32_t)_batt_filt_mv;
    if (d > W15_BATT_SPIKE_MV || d < -W15_BATT_SPIKE_MV) {
      return (uint16_t)_batt_filt_mv;
    }
    _batt_filt_mv = (_batt_filt_mv * 7 + mv) / 8;
  }
  return (uint16_t)_batt_filt_mv;
}
