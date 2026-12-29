#include "M19FactoryBootGate.h"

#include <Arduino.h>
#include <esp_ota_ops.h>
#include <esp_partition.h>
#include <esp_system.h>

#include "M19AdcButtons.h"
#include "m19_pins.h"

#ifndef M19_FACTORY_HOLD_MS
  #define M19_FACTORY_HOLD_MS 1000
#endif
#ifndef M19_FACTORY_PROBE_MS
  #define M19_FACTORY_PROBE_MS 50
#endif

#if !defined(M19_DISABLE_FACTORY_BOOT_GATE)

static bool upHeldFor(unsigned hold_ms) {
  unsigned long start = millis();
  while ((millis() - start) < hold_ms) {
    M19Keys::poll();
    if (!M19Keys::pressed(M19Keys::UP)) {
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
    Serial.println("M19 boot gate: factory partition not found");
    return;
  }

  const esp_partition_t *running = esp_ota_get_running_partition();
  if (running && running->address == fac->address) {
    return;
  }

  esp_err_t err = esp_ota_set_boot_partition(fac);
  if (err != ESP_OK) {
    Serial.printf("M19 boot gate: set_boot_partition failed: %s\n", esp_err_to_name(err));
    return;
  }

  Serial.printf("M19 boot gate: UP held -> factory @0x%x (%s)\n",
                (unsigned)fac->address, fac->label);
  Serial.flush();
  delay(50);
  esp_restart();
}

void m19FactoryBootGate() {
  M19Keys::begin(PIN_KEY_ADC);

  /* Fast path: no UP in probe window → continue MeshCore with almost no delay. */
  bool saw_up = false;
  unsigned long t0 = millis();
  while ((millis() - t0) < M19_FACTORY_PROBE_MS) {
    M19Keys::poll();
    if (M19Keys::pressed(M19Keys::UP)) {
      saw_up = true;
      break;
    }
    delay(5);
  }
  if (!saw_up) {
    return;
  }

  Serial.println("M19 boot gate: UP detected, waiting for long-press...");
  if (!upHeldFor(M19_FACTORY_HOLD_MS)) {
    Serial.println("M19 boot gate: UP released early, MeshCore");
    return;
  }

  jumpToFactory();
}

#else

void m19FactoryBootGate() {}

#endif
