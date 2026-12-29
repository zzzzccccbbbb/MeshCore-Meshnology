# Meshnology W15 (AM36-FN)

ESP32-S3 + Semtech **LR2021** + SSD1306 I2C OLED。

引脚以厂测 `~/esp32/w15/w15`（`lr20xx_hal.h` / `esp_port`）为准。

## Environments

| Env | Notes |
|-----|--------|
| `meshnology_w15_companion_radio_ble` | Companion over BLE（`@@MAC8`） |
| `meshnology_w15_companion_radio_usb` | Companion over USB Serial |
| `meshnology_w15_companion_radio_wifi` | Companion over WiFi |
| `meshnology_w15_repeater` | Repeater + OLED UI |
| `meshnology_w15_room_server` | Room server |

## Hardware notes

- **Flash / PSRAM**: 8 MB QIO + OPI PSRAM（`esp32-s3-devkitc-1` + `boards/w15_dual_8MB.csv`）。
- **LoRa**: LR2021，SPI `40/41/42/39`，RST/BUSY/IRQ `38/17/21`；默认 **`LR2021_TCXO_VOLTAGE=1.8f`**，init `-707/-706` 时回退 `0.0f`。
- **OLED**: I2C SDA/SCL `5/4`，VEXT `45`（低有效），无 RST。
- **按键**: GPIO0（BOOT），低有效。
- **电池**: GPIO8 ADC，分压 ×2.0。
- **产测 strap**: **GPIO47**，内部上拉；上电拉低 → 厂测，悬空/高 → MeshCore。

## Dual image (MeshCore + factory)

Partition table: `boards/w15_dual_8MB.csv`（与 `~/esp32/w15/w15/partitions.csv` 同步）

| Slot | Offset | Size | App |
|------|--------|------|-----|
| ota_0 `meshcore` | `0x10000` | 3 MiB | this MeshCore firmware |
| ota_1 `factory` | `0x310000` | 3 MiB | `~/esp32/w15/w15` factory test |

Boot: pull **GPIO47 to GND** at power-on → jump to factory; otherwise MeshCore.  
Factory sets next boot back to MeshCore, so the following reset returns here.

Merge both apps into one flash image:

```bash
pio run -e meshnology_w15_companion_radio_ble
# rebuild factory under ~/esp32/w15/w15 after partitions.csv sync
./scripts/merge_w15_dual_bin.sh -o w15_dual_merged.bin
```

Flash: `esptool.py --chip esp32s3 write_flash 0x0 w15_dual_merged.bin`（**8MB**）。

## Build

```bash
pio run -e meshnology_w15_companion_radio_ble
pio run -e meshnology_w15_companion_radio_ble -t mergebin
```
