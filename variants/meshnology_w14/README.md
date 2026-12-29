# Meshnology W14

ESP32-S3 + Semtech **SX1262**（直连 GPIO）+ SSD1315/1306 I2C OLED + 蜂鸣器 + WS2812。

引脚以厂测 `~/esp32/w14/w14/components/esp_port/board_pins.h` 为准（厂测 README 脚位表可能过期）。

## Environments

| Env | Notes |
|-----|--------|
| `meshnology_w14_companion_radio_ble` | Companion over BLE（`@@MAC8`） |
| `meshnology_w14_companion_radio_usb` | Companion over USB Serial |
| `meshnology_w14_companion_radio_wifi` | Companion over WiFi |
| `meshnology_w14_repeater` | Repeater + OLED UI |
| `meshnology_w14_room_server` | Room server |

## Hardware notes

- **Flash / PSRAM**: 16 MB QIO + OPI PSRAM（`boards/meshnology_w14.json`）。
- **LoRa**: SX1262，SPI `12/10/11/13`，RST/DIO1/BUSY `15/14/9`；**DIO2 作 RF 开关**；默认 **`SX126X_DIO3_TCXO_VOLTAGE=1.8`（有源 TCXO）**，init 失败回退 `0.0`（无源 XTAL）。
- **OLED**: I2C SDA/SCL/RST `18/17/15`，地址 `0x3C`；MeshCore UI 按 128×64（与厂测 `esp_oled_port` 一致）；`DISPLAY_ROTATION=2`（180°）。
- **共享 RST**：OLED RST 与 LoRa RST 同为 **GPIO15**；若后续硬件改脚，同步改 `P_LORA_RESET` / `PIN_OLED_RESET`。
- **按键**: GPIO38，低有效（非 BOOT）；上电长按约 1s 可进厂测分区。
- **无电池 ADC / GPS / MCP**；充电图标用 USB 插入检测（`HWCDC::isPlugged()`）。

## Dual image (MeshCore + factory)

Partition table: `boards/w14_dual_16MB.csv`（与 `~/esp32/w14/w14/partitions.csv` 同步）

| Slot | Offset | App |
|------|--------|-----|
| ota_0 `meshcore` | `0x10000` | this MeshCore firmware |
| ota_1 `factory` | `0x650000` | `~/esp32/w14/w14` factory test |

Boot: hold **USER (GPIO38) ~1s** at power-on → jump to factory; otherwise MeshCore.  
Factory sets next boot back to MeshCore, so the following reset returns here.

Merge both apps into one flash image:

```bash
pio run -e meshnology_w14_companion_radio_ble
# rebuild factory under ~/esp32/w14/w14 after partitions.csv sync
./scripts/merge_w14_dual_bin.sh -o w14_dual_merged.bin
```

Flash: `esptool.py --chip esp32s3 write_flash 0x0 w14_dual_merged.bin`（16MB）。

## Build

```bash
pio run -e meshnology_w14_companion_radio_ble
pio run -e meshnology_w14_companion_radio_ble -t mergebin
```

烧录合并镜像到 `0x0`，flash 选 **16MB**。
