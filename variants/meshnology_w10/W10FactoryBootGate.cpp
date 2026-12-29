#include "W10FactoryBootGate.h"

#include <Arduino.h>
#include <esp_ota_ops.h>
#include <esp_partition.h>
#include <esp_system.h>

#include "w10_pins.h"

#ifndef W10_FACTORY_HOLD_MS
  #define W10_FACTORY_HOLD_MS 1000
#endif
#ifndef W10_FACTORY_PROBE_MS
  #define W10_FACTORY_PROBE_MS 50
#endif

#if !defined(W10_DISABLE_FACTORY_BOOT_GATE)

/* OK is active-low with internal pull-up. */
static bool okPressed() {
  return digitalRead(PIN_OK_BTN) == LOW;
}

static bool okHeldFor(unsigned hold_ms) {
  unsigned long start = millis();
  while ((millis() - start) < hold_ms) {
    if (!okPressed()) {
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
    Serial.println("W10 boot gate: factory partition not found");
    return;
  }

  const esp_partition_t *running = esp_ota_get_running_partition();
  if (running && running->address == fac->address) {
    return;
  }

  esp_err_t err = esp_ota_set_boot_partition(fac);
  if (err != ESP_OK) {
    Serial.printf("W10 boot gate: set_boot_partition failed: %s\n", esp_err_to_name(err));
    return;
  }

  Serial.printf("W10 boot gate: OK held -> factory @0x%x (%s)\n",
                (unsigned)fac->address, fac->label);
  Serial.flush();
  delay(50);
  esp_restart();
}

void w10FactoryBootGate() {
  pinMode(PIN_OK_BTN, INPUT_PULLUP);

  /* Fast path: no OK press in probe window → continue MeshCore. */
  bool saw_ok = false;
  unsigned long t0 = millis();
  while ((millis() - t0) < W10_FACTORY_PROBE_MS) {
    if (okPressed()) {
      saw_ok = true;
      break;
    }
    delay(5);
  }
  if (!saw_ok) {
    return;
  }

  Serial.println("W10 boot gate: OK detected, waiting for long-press...");
  if (!okHeldFor(W10_FACTORY_HOLD_MS)) {
    Serial.println("W10 boot gate: OK released early, MeshCore");
    return;
  }

  jumpToFactory();
}

#else

void w10FactoryBootGate() {}

#endif
