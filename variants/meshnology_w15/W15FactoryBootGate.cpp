#include "W15FactoryBootGate.h"

#include <Arduino.h>
#include <esp_ota_ops.h>
#include <esp_partition.h>
#include <esp_system.h>

#include "w15_pins.h"

#ifndef W15_FACTORY_PROBE_MS
  #define W15_FACTORY_PROBE_MS 50
#endif
#ifndef W15_FACTORY_STABLE_READS
  #define W15_FACTORY_STABLE_READS 3
#endif

#if !defined(W15_DISABLE_FACTORY_BOOT_GATE)

static bool strapLow() {
  return digitalRead(PIN_FACTORY_STRAP) == LOW;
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
    Serial.println("W15 boot gate: factory partition not found");
    return;
  }

  const esp_partition_t *running = esp_ota_get_running_partition();
  if (running && running->address == fac->address) {
    return;
  }

  esp_err_t err = esp_ota_set_boot_partition(fac);
  if (err != ESP_OK) {
    Serial.printf("W15 boot gate: set_boot_partition failed: %s\n", esp_err_to_name(err));
    return;
  }

  Serial.printf("W15 boot gate: strap GPIO%d LOW -> factory @0x%x (%s)\n",
                PIN_FACTORY_STRAP, (unsigned)fac->address, fac->label);
  Serial.flush();
  delay(50);
  esp_restart();
}

void w15FactoryBootGate() {
  pinMode(PIN_FACTORY_STRAP, INPUT_PULLUP);

  /* Require a few consecutive LOW samples within the probe window. */
  int low_count = 0;
  unsigned long t0 = millis();
  while ((millis() - t0) < W15_FACTORY_PROBE_MS) {
    if (strapLow()) {
      if (++low_count >= W15_FACTORY_STABLE_READS) {
        jumpToFactory();
        return;
      }
    } else {
      low_count = 0;
    }
    delay(5);
  }
}

#else

void w15FactoryBootGate() {}

#endif
