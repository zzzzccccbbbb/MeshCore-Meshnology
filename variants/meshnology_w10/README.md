# Meshnology W10 (MeshCore)

ESP32-S3 + Semtech **SX1262** + MCP23017 IO expander + 3.5" ST7796 **240×240 square** LCD + AXP2101 PMIC.

## Dual image (MeshCore + factory)

Partition table: `boards/w10_dual_16MB.csv`

| Slot | Offset | App |
|------|--------|-----|
| ota_0 `meshcore` | `0x10000` | this MeshCore firmware |
| ota_1 `factory` | `0x650000` | `~/esp32/w10/w10_factory` factory test |

Boot: hold **OK (GPIO15, active-low) ~1s** at power-on → jump to factory; short press / release early stays on MeshCore.  
Factory sets next boot back to MeshCore, so the following reset returns here.

Merge both apps into one flash image (includes empty SPIFFS so `erase_flash` + full write does not hit `SPIFFS: mount failed, -10025`):

```bash
pio run -e meshnology_w10_companion_radio_ble
# rebuild factory under ~/esp32/w10/w10_factory after partitions.csv sync
./scripts/merge_w10_dual_bin.sh -o w10_dual_merged.bin
esptool.py --chip esp32s3 erase_flash
esptool.py --chip esp32s3 write_flash --flash_mode dio --flash_freq 80m --flash_size 16MB 0x0 w10_dual_merged.bin
```

## Environments

| Env | Notes |
|-----|--------|
| `meshnology_w10_repeater` | Repeater + ST7796 UI |
| `meshnology_w10_companion_radio_usb` | Companion over USB Serial |
| `meshnology_w10_companion_radio_ble` | Companion over BLE |
| `meshnology_w10_companion_radio_wifi` | Companion over WiFi |
| `meshnology_w10_room_server` | Room server (+ GPS UART optional) |

Default RF: MeshCore root `LORA_FREQ=869.618` (868 MHz band).

## Hardware notes

- **OK key**: GPIO15, active-low + internal pull-up.
  - Boot: hold ~1s → jump to factory test (unchanged).
  - Runtime (companion UI): short press → previous page; long press → confirm (`KEY_ENTER`).
- **BOOT / user button**: GPIO0 (UI / deep-sleep wake). Short → next page; long → confirm. Do not use for dual-boot select.
- **LoRa**: SX1262 with DIO2 as RF switch; **active TCXO via DIO3 @ 3.0V** (aligned with factory `esp_lora_port`).
- **LoRa control pins** (RST / DIO1 / BUSY) are on **MCP23017** EXIO3/9/10, not MCU GPIO. RadioLib access goes through `Mcp23017Hal`.
- **SPI2 is shared** between LoRa (CS=14), LCD (CS=10) and SD (CS=9). Boot holds all three CS high (`holdSharedSpiCsIdle`) so an inserted SD card cannot cause `radio init failed: -707`. Board also exposes `lockSharedSpi()` / `unlockSharedSpi()`; radio HAL and `ST7796Display` take the mutex around SPI transactions.
- **Display**: ST7796 240×240 square panel via `ST7789LCDDisplay` RGB332 framebuffer (draw off-screen, blit once in `endFrame` — no page-switch flash). Auto-off is soft sleep (backlight only); wake skips panel re-init and turns LEDA on after the first blit.
- **Deep sleep**: DIO1 is not an RTC GPIO, so packet-wakeup via `ext1` is **not available**. Wake sources are timer and/or user button (GPIO0).
- **AXP2101**: battery mV via `getBattMilliVolts()` (EMA + spike reject) / `getStableBattMilliVolts()` for low-power decisions; charging icon via `isExternalPowered()`. CHGLED = `XPOWERS_CHG_LED_CTRL_CHG`; charge 1000mA / 4.2V. Low battery: PMU `setSysPowerDownVoltage(3300)`; soft threshold `AUTO_SHUTDOWN_MILLIVOLTS=3400`. Boot splash **and** runtime checks both show black **Low Power Off...** then `powerOff()` → AXP `shutdown()`.
- **GPS** (room_server): UART 43/44; RST/WAKE via MCP23017 EXIO11/12 when `ENV_INCLUDE_GPS=1`.

## Build / flash

```bash
pio run -e meshnology_w10_repeater
pio run -e meshnology_w10_companion_radio_ble
pio run -e meshnology_w10_companion_radio_ble -t upload
```
