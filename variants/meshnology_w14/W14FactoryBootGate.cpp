#include "W14FactoryBootGate.h"

#include <Arduino.h>
#include <esp_ota_ops.h>
#include <esp_partition.h>
#include <esp_system.h>

#include "w14_pins.h"

#ifndef W14_FACTORY_HOLD_MS
  #define W14_FACTORY_HOLD_MS 1000
#endif
#ifndef W14_FACTORY_PROBE_MS
  #define W14_FACTORY_PROBE_MS 50
#endif

#if !defined(W14_DISABLE_FACTORY_BOOT_GATE)

static bool userPressed() {
  return digitalRead(PIN_USER_BTN) == LOW;
}

static bool userHeldFor(unsigned hold_ms) {
  unsigned long start = millis();
  while ((millis() - start) < hold_ms) {
    if (!userPressed()) {
      return false;
    }
    delay(10);
  }
  return true;
}

static const esp_partition_t *findFactoryPartition() {
  const esp_partition_t *p =
      esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_1, NULL);
  if (p) {
    return p;
  }
  return esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_FACTORY, "factory");
}

static void jumpToFactory() {
  const esp_partition_t *fac = findFactoryPartition();
  if (!fac) {
    Serial.println("W14 boot gate: factory partition not found");
    return;
  }

  const esp_partition_t *running = esp_ota_get_running_partition();
  if (running && running->address == fac->address) {
    return;
  }

  esp_err_t err = esp_ota_set_boot_partition(fac);
  if (err != ESP_OK) {
    Serial.printf("W14 boot gate: set_boot_partition failed: %s\n", esp_err_to_name(err));
    return;
  }

  Serial.printf("W14 boot gate: USER held -> factory @0x%x (%s)\n",
                (unsigned)fac->address, fac->label);
  Serial.flush();
  delay(50);
  esp_restart();
}

void w14FactoryBootGate() {
  pinMode(PIN_USER_BTN, INPUT_PULLUP);

  /* Fast path: USER not pressed in probe window → MeshCore with almost no delay. */
  bool saw_user = false;
  unsigned long t0 = millis();
  while ((millis() - t0) < W14_FACTORY_PROBE_MS) {
    if (userPressed()) {
      saw_user = true;
      break;
    }
    delay(5);
  }
  if (!saw_user) {
    return;
  }

  Serial.println("W14 boot gate: USER detected, waiting for long-press...");
  if (!userHeldFor(W14_FACTORY_HOLD_MS)) {
    Serial.println("W14 boot gate: USER released early, MeshCore");
    return;
  }

  jumpToFactory();
}

#else

void w14FactoryBootGate() {}

#endif
