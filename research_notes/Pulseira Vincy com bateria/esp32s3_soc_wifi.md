# ESP32-S3 (S3R8, octal PSRAM) SoC + radio power budget for continuous audio + Wi-Fi (Vincy bracelet, Arduino-ESP32 2.0.14 / IDF 4.4)

Scope: SoC + Wi-Fi radio only (no display, backlight, motor, LDO/charger losses, which other notes cover). Every number below says whether it is a datasheet typical, an Espressif measurement, or a community measurement. Source code citations point to the exact tags the firmware uses (arduino-esp32 `2.0.14`, esp-idf `release/v4.4`).

## 1. Datasheet figures (ESP32-S3 Series Datasheet v2.2, 2026-03-05)

### Takeaway
At 80 MHz with Wi-Fi clock-gated (no RF activity), the chip draws about 22 mA idle (WAITI) to 28 mA with one core busy when unused peripheral clocks are gated. With all peripheral clocks on, the figures are 36 to 43 mA. Wi-Fi RX costs about 88 to 91 mA (whole chip, CPU idle). TX peaks at 283 to 340 mA at 18 to 21 dBm. The modem-sleep numbers are specified for parts without PSRAM, so the S3R8 "might be higher".

### Cited Findings
- **Document identity:** ESP32-S3 Series Datasheet **v2.2, dated 2026-03-05** (v2.1 2025-11-28, v2.0 2025-04-24). Current consumption is in **Section 5.6** (5.6.1 Active mode with Tables 5-7 and 5-8; 5.6.2 Other modes with Tables 5-9 and 5-10). — [ESP32-S3 Datasheet v2.2 (PDF)](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf) (the old URL https://www.espressif.com/sites/default/files/documentation/esp32-s3_datasheet_en.pdf redirects there)
- **Measurement conditions (5.6.1):** 3.3 V supply, 25 °C ambient. "TX current consumption is rated at a 100% duty cycle." "RX current consumption is rated when the peripherals are disabled and the CPU idle." — [Datasheet v2.2 §5.6.1](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf)
- **Table 5-7, Wi-Fi (2.4 GHz) Active mode. The column is labelled "Peak (mA)".**
  - TX 802.11b 1 Mbps @21 dBm: **340 mA**
  - TX 802.11g 54 Mbps @19 dBm: **291 mA**
  - TX 802.11n HT20 MCS7 @18.5 dBm: **283 mA**
  - TX 802.11n HT40 MCS7 @18 dBm: **286 mA**
  - RX 802.11b/g/n HT20: **88 mA**
  - RX 802.11n HT40: **91 mA**
  - Source: [Datasheet v2.2 Table 5-7](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf)
- **Table 5-8, Bluetooth LE Active mode (Peak, mA):**
  - TX @21.0 dBm: **335 mA**
  - TX @9.0 dBm: **193 mA**
  - TX @0 dBm: **176 mA**
  - TX at a low-power setting: **116 mA**. Text extraction printed it as "@ 15.0 dBm". It is almost certainly a negative dBm value, because the same extraction dropped every minus sign (for example "40 … 150 °C" for the storage temperature). Check the PDF.
  - RX: **93 mA**
  - Source: [Datasheet v2.2 Table 5-8](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf)
- **Table 5-9, Modem-sleep (CPU running, Wi-Fi/BT clock-gated).** "Typ1" means all peripheral clocks disabled; "Typ2" means all peripheral clocks enabled. Values in mA:

  | CPU | WAITI (both cores idle) | 1 core 32-bit load | 2 cores 32-bit | 1 core 128-bit | 2 cores 128-bit |
  |---|---|---|---|---|---|
  | 40 MHz | 13.2 / 18.8 | 16.2 / 21.8 | 18.7 / 24.4 | 19.9 / 25.4 | 23.0 / 28.8 |
  | **80 MHz** | **22.0 / 36.1** | **28.4 / 42.6** | 33.1 / 47.3 | 35.1 / 49.6 | 41.8 / 56.3 |
  | 160 MHz | 27.6 / 42.3 | 39.9 / 54.6 | 49.6 / 64.1 | 54.4 / 69.2 | 66.7 / 81.1 |
  | 240 MHz | 32.9 / 47.6 | 51.2 / 65.9 | 66.2 / 81.3 | 72.4 / 87.9 | 91.7 / 107.9 |

  The rows were rebuilt from the PDF text: 20 values in order, 5 per frequency. — [Datasheet v2.2 Table 5-9](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf)
- **Table 5-9 notes:**
  - "In Modem-sleep mode, Wi-Fi is clock gated, and the current consumption might be higher when accessing flash. For a flash rated at 80 Mbit/s, in SPI 2-line mode the consumption is 10 mA."
  - Section 5.6.2 says these figures apply to ESP32-S3 and S3FH8. "Since ESP32-S3R2, ESP32-S3RH2, ESP32-S3R8 … are embedded with PSRAM, their current consumption might be higher."
  - Source: [Datasheet v2.2 §5.6.2](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf)
- **Table 5-10, Low-power modes:**
  - Light-sleep (VDD_SPI and Wi-Fi powered down, GPIOs high-Z): **240 µA**
  - Light-sleep with ULP-FSM: 170 µA; with ULP-RISC-V: 190 µA
  - Deep-sleep, RTC memory + RTC peripherals: **8 µA**; RTC memory only: 7 µA; ULP sensor-monitored: 18 µA
  - Power off (CHIP_PU low): 1 µA
  - For PSRAM parts, add PSRAM in light-sleep: "**140 µA for 8 MB 8-line PSRAM (3.3 V)**, 200 µA for 8 MB 8-line PSRAM (1.8 V)".
  - Source: [Datasheet v2.2 Table 5-10](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf)
- **ESP32-S3R8 part data:** 8 MB Octal SPI PSRAM in-package, VDD_SPI **3.3 V**, recommended ambient temperature **–40 to 65 °C**. The R8V (1.8 V) is end of life. — [Datasheet v2.2 Table 1-1](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf)
- **Recommended operating conditions (Table 5-2):**
  - VDDA, VDD3P3, VDD3P3_RTC and VDD3P3_CPU: 3.0 / 3.3 / 3.6 V (min/typ/max)
  - Cumulative input current: min **0.5 A**. "If you use a single power supply, the recommended output current is 500 mA or more."
  - Source: [Datasheet v2.2 Table 5-2](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf)
- **Espressif module measurement (not the datasheet):** an ESP32-S3-WROOM-1 module (no PSRAM) running the deep_sleep example draws about **23.88 mA** in its active phase (78.32 mW) and 8.14 µA in deep sleep. — [ESP-IDF "Current Consumption Measurement of Modules" (ESP32-S3)](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/api-guides/current-consumption-measurement-modules.html)

### Inferences
- The "Peak" TX values are rated at 100 % duty, so they are really steady-state TX currents. In practice, TX is a burst lasting from microseconds to a few milliseconds per frame. For brownout analysis, treat **~340 mA** as the worst-case SoC draw during TX at max power (802.11b, the robust rate used for beacons, management frames and low-RSSI links). Treat 283–291 mA as the draw during OFDM data frames.
- The Vincy firmware runs at 80 MHz. One core does the FFT about 2.5 ms out of every 16 ms (about 16 % duty); the rest of the time both cores sit in WAITI. Weighted from Table 5-9, the CPU contribution is about 22 + 0.16 × (28.4 − 22.0) ≈ **23 mA** with peripheral clocks gated, or 36.1 + 0.16 × 6.5 ≈ **37 mA** with all peripheral clocks on. The real value lies between these, because I2S, GDMA, SPI/LCD, timers and USB-Serial-JTAG clocks are on while the rest are gated. A reasonable planning band for the SoC alone, with no RF, is **~25–35 mA**.
- 80 MHz instead of 240 MHz saves about 11 mA at WAITI (32.9 → 22.0, Typ1). Dropping to 40 MHz would save another ~9 mA, but Wi-Fi requires ≥80 MHz CPU.

### Gaps
- No datasheet number isolates the extra active-mode (non-sleep) current of the 8 MB octal PSRAM. The datasheet only says "might be higher" and gives the 140 µA light-sleep standby adder.
- No datasheet duration is given for TX bursts. The duration depends on frame length and PHY rate; see section 5.

## 2. Measured averages in STA mode with modem sleep (MIN vs MAX modem, DTIM, listen interval) and the cost of an idle TCP/WebSocket connection

### Takeaway
Espressif's own ESP32-S3 measurements (160 MHz, STA connected, min modem) show an average of **40.1 / 38.7 / 38.2 mA** at DTIM 1 / 3 / 10 without DFS. The floor is ~37.9 mA, so beacon wake-ups add only ~0.3–2.3 mA on average. The CPU floor dominates, not the radio. No source measures the incremental cost of an idle TCP/WebSocket connection. Reasoning from frame airtime suggests it is negligible unless keep-alives or pings are frequent.

### Cited Findings
- **ESP32-S3, Espressif-measured, CPU 160 MHz, Min Modem, shielded box. Average / Max / Min in mA:**

  | DTIM | DFS OFF (avg / max / min) | DFS ON (avg / max / min) |
  |---|---|---|
  | 1 | **40.1 / 235.8 / 37.8** | **20.7 / 113.5 / 15.0** |
  | 3 | **38.7 / 267.2 / 37.9** | **19.9 / 113.4 / 15.0** |
  | 10 | **38.2 / 259.7 / 37.9** | **19.5 / 113.4 / 15.0** |

  Source: [ESP-IDF "Low Power Mode in Wi-Fi Scenarios" (ESP32-S3, latest)](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/api-guides/low-power-mode/low-power-mode-wifi.html)
- **Same page, Auto Light-sleep + Wi-Fi (160 MHz, default Wi-Fi settings), avg / max / min in mA:**
  - DTIM1: **2.45 / 120.21 / 0.28**
  - DTIM3: **1.33 / 120.25 / 0.28**
  - DTIM10: **0.93 / 120.04 / 0.28**
  - Deep-sleep: 6.8–6.9 µA
  - Source: [ESP-IDF Low Power Wi-Fi (ESP32-S3)](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/api-guides/low-power-mode/low-power-mode-wifi.html)
- **No Max-Modem numbers:** the same page publishes no figures for `WIFI_PS_MAX_MODEM`. It shows a `LISTEN_INTERVAL` = 3 code example. It says Max Modem saves more power with long intervals but can miss DTIM broadcast data. It attributes the DFS savings to lowering frequency in the "base current" phase between Wi-Fi events. — [ESP-IDF Low Power Wi-Fi (ESP32-S3)](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/api-guides/low-power-mode/low-power-mode-wifi.html)
- **IDF v4.4 Wi-Fi guide (ESP32-S3):**
  - Modem-sleep works only in Station-only mode, while connected to an AP.
  - "In minimum power save mode, station wakes up every DTIM to receive beacon"; in maximum mode it wakes every listen interval.
  - The listen interval is set via `esp_wifi_set_config()` before connecting. "DTIM is determined by AP."
  - "The default Modem-sleep mode is WIFI_PS_MIN_MODEM."
  - Source: [ESP-IDF v4.4.7 Wi-Fi Driver guide (ESP32-S3)](https://docs.espressif.com/projects/esp-idf/en/v4.4.7/esp32s3/api-guides/wifi.html)
- **Arduino 2.0.14 behaviour:**
  - `_sleepEnabled` defaults to `WIFI_PS_MIN_MODEM` on every target except ESP32-S2, where it defaults to `WIFI_PS_NONE`.
  - `WiFi.setSleep(true)` maps to `WIFI_PS_MIN_MODEM`. `setSleep(wifi_ps_type_t)` can select `WIFI_PS_MAX_MODEM`.
  - `esp_wifi_set_ps()` is applied only if the mode includes STA (`getMode() & WIFI_MODE_STA`) and on the STA_START event.
  - Source: [arduino-esp32 2.0.14 WiFiGeneric.cpp](https://github.com/espressif/arduino-esp32/blob/2.0.14/libraries/WiFi/src/WiFiGeneric.cpp)
- **Arduino 2.0.14 listen interval:** `WiFi.begin()` fills `wifi_sta_config.listen_interval = 0` by default. Using Max Modem with a custom interval needs a `setSleep(WIFI_PS_MAX_MODEM)` call plus a listen interval passed through `esp_wifi_set_config` or the extended `begin` arguments. — [arduino-esp32 2.0.14 WiFiSTA.cpp](https://github.com/espressif/arduino-esp32/blob/2.0.14/libraries/WiFi/src/WiFiSTA.cpp)
- **Arduino 2.0.14 prebuilt sdkconfig (ESP32-S3):**
  - `CONFIG_PM_ENABLE` is not set
  - `CONFIG_FREERTOS_HZ=1000`
  - `CONFIG_ESP_PHY_MAX_WIFI_TX_POWER=20`
  - `CONFIG_ESP32S3_DEFAULT_CPU_FREQ_240=y`
  - `CONFIG_ESP_WIFI_SLP_IRAM_OPT` is not set
  - `CONFIG_ESP_WIFI_SLP_BEACON_LOST_OPT` is not set
  - Source: [arduino-esp32 2.0.14 tools/sdk/esp32s3/sdkconfig](https://github.com/espressif/arduino-esp32/blob/2.0.14/tools/sdk/esp32s3/sdkconfig)
- **Classic ESP32, not S3 (for comparison only):**
  - Espressif's ESP32 Wi-Fi low-power table lists about 31.12 mA (DTIM1), 28.81 mA (DTIM3) and 29.66 mA (DTIM10) in station power-save, plus a ~5 µA deep-sleep row. This came from a search-result snippet, and which column these sit in was not verified.
  - Source: [ESP-IDF Low Power Wi-Fi (ESP32)](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-guides/low-power-mode/low-power-mode-wifi.html)
- **Community, classic ESP32, anecdotal:** an esp32.com user measured modem sleep with a shunt at ~50 mA most of the time and ~150 mA for the rest. Espressif staff described the datasheet ~20 mA figure as a test-mode value. A reply said using a single core saves ~4 mA. — [esp32.com "Minimizing power consumption while connected to WiFi"](https://esp32.com/viewtopic.php?p=9940)

### Inferences
- **Scaling the Espressif S3 data to Vincy (80 MHz fixed, no DFS):**
  - The measured 160 MHz floor (37.8–37.9 mA) sits between datasheet Typ1 and Typ2 at 160 MHz WAITI (27.6 / 42.3).
  - Datasheet WAITI drops by 5.6 to 6.2 mA from 160 to 80 MHz, so the expected STA modem-sleep floor at 80 MHz is about **31–33 mA**.
  - Add the DTIM beacon overhead (+0.3 to +2.3 mA), the FFT duty (+~1 mA) and unknown PSRAM/flash-cache activity.
  - Estimated SoC+radio average in STA mode is about **33–38 mA**. A conservative planning figure is **40 mA**, or **45 mA** if margin is wanted for PSRAM, router broadcast traffic and a poor RSSI that forces 1 Mbps retries.
- Beacon overhead is small in absolute terms: avg minus min is 2.3 mA at DTIM1 and 0.3 mA at DTIM10. So **Max Modem or a longer listen interval would save at most ~1–2 mA** for Vincy, while adding RX latency and broadcast loss. It is not worth the risk compared with the CPU floor.
- **TCP/WebSocket idle cost (reasoned estimate, no measurement found):**
  - An open but idle TCP socket generates no radio traffic. lwIP TCP keep-alive is off unless `SO_KEEPALIVE` is set. Whether the WebSocket library sends pings is library-specific.
  - Each pushed JSON message costs roughly one data frame plus the AP's ACK and a TCP ACK. That is about 1–3 ms of radio-on at ~100–300 mA, or ~0.3–1 mC per message.
  - At 1 message per 10 s that is ≈0.03–0.1 mA average; at 1 per minute it is <0.02 mA. Negligible next to the ~32 mA floor.
- **Latency trade-off:** in modem sleep, packets sent from the phone to the bracelet are buffered by the AP until the next DTIM. Expect up to ~102 ms (DTIM1) or ~307 ms (DTIM3) of added downlink latency. Uplink pushes from the bracelet go out immediately.
- **DFS is the big lever in Espressif's data** (40.1 → 20.7 mA). It is unavailable in stock Arduino 2.0.14 (`CONFIG_PM_ENABLE` off) and is largely blocked by the I2S PM lock; see section 4.

### Gaps
- No ESP32-S3 measurement was found for STA idle at 80 MHz, for Max Modem with listen interval 3 or 10, or with an open TCP/WebSocket connection. No published Joulescope or PPK2 trace for the S3 in this exact configuration was found.
- No data was found on how much router broadcast/multicast traffic (ARP, mDNS, SSDP from a home network) adds in Min Modem. It is router- and network-dependent.
- The default listen interval used when `listen_interval = 0` (believed to be 3 beacon intervals per the IDF `wifi_sta_config_t` docs) was not verified in this session.

## 3. SoftAP mode current (fallback "Vincy-pulseira")

### Takeaway
The ESP32-S3 SoftAP has no power save: the radio receives continuously, so the chip sits at RX current (~88–91 mA, CPU idle) plus beacon TX bursts and CPU load. Expect roughly **100–130 mA** average for SoC+radio, about 3× the STA modem-sleep figure. Community numbers for classic ESP32 boards in AP mode are 130–160 mA at board level.

### Cited Findings
- IDF v4.4 for ESP32-S3: "Currently ESP32-S3 AP doesn't support all of the power save feature defined in Wi-Fi specification." The AP caches unicast data for connected stations that are in power-save, but not multicast. Modem-sleep is described for Station-only mode. — [ESP-IDF v4.4.7 Wi-Fi guide (ESP32-S3)](https://docs.espressif.com/projects/esp-idf/en/v4.4.7/esp32s3/api-guides/wifi.html)
- Arduino 2.0.14 `setSleep()` calls `esp_wifi_set_ps()` only when the mode includes STA. In pure `WIFI_AP` mode, `WiFi.setSleep(true)` has no effect. — [arduino-esp32 2.0.14 WiFiGeneric.cpp](https://github.com/espressif/arduino-esp32/blob/2.0.14/libraries/WiFi/src/WiFiGeneric.cpp)
- Community (esp32.com): `esp_wifi_set_ps` "won't work" in SoftAP mode because it applies only to station mode, and a SoftAP must keep the radio on to receive. — [esp32.com thread](https://esp32.com/viewtopic.php?p=9940)
- Community, classic ESP32 DevKit V4 in Wi-Fi AP mode: **130 mA to 160 mA** at board level. A reply suggests only lowering CPU frequency or TX power. — [esp32.com t=23233 "ESP32 devkit V4 current consumption"](https://esp32.com/viewtopic.php?t=23233) (seen via search snippet; the page itself returned a bot-check when fetched)
- Datasheet RX current, chip-level, peripherals disabled, CPU idle: 88 mA (HT20) / 91 mA (HT40). — [Datasheet v2.2 Table 5-7](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf)

### Inferences
- **SoftAP with no client:** RX-on floor ≈ 88–91 mA (chip-level, CPU idle). Add the CPU/peripheral delta at 80 MHz with FFT (a few mA up to ~15 mA if peripheral clocks are counted as in Typ2). Add beacon TX every 102.4 ms: a ~250-byte beacon at 1 Mbps takes ≈2.2 ms at ~300–340 mA, about 2 % duty, or ≈ +5–7 mA. The beacon length and rate are estimates; the ESP AP's beacon rate was not verified. **Estimated total ≈ 95–115 mA.**
- **With a phone connected:** add a few mA for the phone's own management and keep-alive traffic and any app polling. The phone normally uses its own power save, so the ESP AP buffers unicast data for it. **Planning figure: 110–130 mA**, with peaks at TX of ~300–340 mA.
- A 2× to 3.5× autonomy penalty versus STA modem sleep is the main battery risk of the fallback mode. Options:
  - limit time in SoftAP (for example, a timeout followed by a periodic STA retry)
  - lower TX power in AP mode
  - prioritise the BLE migration

### Gaps
- No ESP32-S3-specific SoftAP measurement was found, either with or without a client, at 80 MHz.
- No source states whether newer IDF versions (5.x/6.x) added AP-side power save for the S3. Only v4.4 docs were checked.

## 4. PSRAM current, I2S DMA vs light sleep, and automatic light sleep / DFS in Arduino 2.0.x

### Takeaway
- **Automatic light sleep and DFS are not usable in stock Arduino-ESP32 2.0.14.** The prebuilt libraries have `CONFIG_PM_ENABLE` off, so `esp_pm_configure()` returns `ESP_ERR_NOT_SUPPORTED`.
- Even with a custom build, the legacy I2S driver holds an `APB_FREQ_MAX` PM lock for the whole duration of each blocking `i2s_read()`. In Vincy that is almost 100 % of the time, which forbids light sleep and pins APB at 80 MHz.
- Light sleep would also clock-gate I2S and drop audio. Realistic savings for this always-listening design are therefore ≈0.
- The PSRAM adder in active mode is undocumented; Espressif only says the current "might be higher".

### Cited Findings
- **Arduino 2.0.14 prebuilt sdkconfig for ESP32-S3:**
  - `# CONFIG_PM_ENABLE is not set`
  - `CONFIG_PM_POWER_DOWN_CPU_IN_LIGHT_SLEEP=y` (irrelevant without PM)
  - `CONFIG_SPIRAM_SPEED_80M=y`
  - The base file has `CONFIG_SPIRAM_MODE_QUAD=y`; OPI builds come from a separate variant.
  - Source: [arduino-esp32 2.0.14 sdkconfig (esp32s3)](https://github.com/espressif/arduino-esp32/blob/2.0.14/tools/sdk/esp32s3/sdkconfig)
- **IDF v4.4 `esp_pm_configure()`** begins with `#ifndef CONFIG_PM_ENABLE return ESP_ERR_NOT_SUPPORTED;`. — [esp-idf release/v4.4 components/esp_pm/pm_impl.c](https://github.com/espressif/esp-idf/blob/release/v4.4/components/esp_pm/pm_impl.c)
- **IDF v4.4 power-management guide (ESP32-S3):**
  - DFS and auto light sleep need `CONFIG_PM_ENABLE` at compile time, which adds 0.2–40 µs interrupt latency. Auto light sleep also needs `CONFIG_FREERTOS_USE_TICKLESS_IDLE`; without it the call returns `ESP_ERR_NOT_SUPPORTED`.
  - Light sleep happens only when no lock is held. In light sleep "peripherals are clock gated, and interrupts … will not be generated."
  - I2S takes `ESP_PM_APB_FREQ_MAX` during transactions, or `ESP_PM_NO_LIGHT_SLEEP` when clocked from APLL.
  - Wi-Fi holds `APB_FREQ_MAX` from `esp_wifi_start()` to `esp_wifi_stop()` and releases it while the radio is off in modem sleep.
  - Bluetooth releases the APB lock in modem sleep but still holds `ESP_PM_NO_LIGHT_SLEEP`.
  - Source: [ESP-IDF v4.4.7 Power Management (ESP32-S3)](https://docs.espressif.com/projects/esp-idf/en/v4.4.7/esp32s3/api-reference/system/power_management.html)
- **IDF v4.4 legacy I2S driver:** `i2s_read()` calls `esp_pm_lock_acquire(p_i2s[i2s_num]->pm_lock)` before its wait-for-DMA loop and releases the lock only on return. The lock type is `ESP_PM_APB_FREQ_MAX`, or `ESP_PM_NO_LIGHT_SLEEP` if APLL is used. — [esp-idf release/v4.4 components/driver/i2s.c (lines ~1985–1988, 2265–2292)](https://github.com/espressif/esp-idf/blob/release/v4.4/components/driver/i2s.c)
- **Espressif S3 data on what PM would buy in a Wi-Fi-only, idle-CPU scenario (160 MHz):**
  - DFS: 40.1 → 20.7 mA at DTIM1.
  - Auto light sleep: 2.45 mA (DTIM1).
  - Source: [ESP-IDF Low Power Wi-Fi (ESP32-S3)](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/api-guides/low-power-mode/low-power-mode-wifi.html)
- **PSRAM:**
  - The datasheet says PSRAM variants' consumption "might be higher" than the Table 5-9 figures.
  - In light sleep, add 140 µA for 8 MB octal PSRAM at 3.3 V.
  - Source: [Datasheet v2.2 §5.6.2, Table 5-10 note 1](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf)
- **Measurement method:** Espressif recommends measuring module current with a Joulescope or Nordic PPK2, not on a dev board, because board circuits add current. — [ESP-IDF Current Consumption Measurement of Modules (ESP32-S3)](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/api-guides/current-consumption-measurement-modules.html)

### Inferences
- **Why there is no light sleep:** `i2s_read()` blocks for ~16 ms waiting for the next 256-sample DMA buffer while holding the PM lock. The lock is held about 100 % of the time, so even a custom PM-enabled build would never enter auto light sleep.
- **Why DFS gains little:**
  - CPU and APB cannot drop below 80 MHz while the APB lock is held.
  - The firmware already runs at 80 MHz fixed.
  - The only remaining DFS lever, 40 MHz in short windows, is unavailable for the same reason.
  - Rough expected saving: **<1–2 mA**, not the 20 mA in Espressif's table, which assumes an idle CPU with no I2S.
- **The I2S/DMA hardware path itself costs little.** At 16 kHz × 32-bit × 2 slots, the I2S clock is ~1 MHz and DMA traffic is ~128 kB/s. Its main power cost is that it forbids sleep.
- **PSRAM:** if buffers (FFT, JSON, display framebuffer) live in internal SRAM, PSRAM sits mostly in standby; its active adder is likely only a few mA or less. This is unverified, so budget **+2–5 mA** as a margin until it is measured. If the LCD framebuffer is streamed from PSRAM continuously, expect more.
- **Ways to cut the base current in this architecture** (none of which needs sleep):
  - keep 80 MHz
  - use one core
  - avoid flash/PSRAM cache misses in the hot loop by putting the audio/FFT code in IRAM
  - gate unused peripheral clocks
  - longer-term, move to the IDF 5.x I2S driver plus ULP/LP-core VAD. This is out of scope here.

### Gaps
- No measured active-mode delta for the S3R8 octal PSRAM (enabled vs disabled, idle vs streaming) was found. An A/B bench measurement is needed.
- No published S3 measurement was found of "Wi-Fi modem sleep + continuous I2S RX at 80 MHz".
- Whether the Arduino 2.0.14 OPI variant (`opi_opi` / `qio_opi` sdk folders) differs in PM or PSRAM settings from the base sdkconfig was not checked. The base file shows `PM_ENABLE` off, and the variants are expected to match.

## 5. Peak current transients, supply recommendations and the brownout detector

### Takeaway
- **Peaks:** design for **~350 mA** SoC peaks during Wi-Fi TX at 20–21 dBm. The datasheet gives 340 mA steady-state at 100 % duty, and Espressif measured maxima of 236–267 mA in modem sleep.
- **Supply:** Espressif requires a supply able to deliver ≥500 mA, ≥10 µF bulk at the power entrance and on VDD3P3, and 0.1 µF at the digital pins.
- **Brownout:** the default detector level in IDF 4.4 / Arduino 2.0.14 for the S3 is level 7 ≈ **2.44 V** (estimate, varies chip to chip) and it resets the chip. This is well below the 3.0 V recommended minimum, so the chip can misbehave or flash writes can fail between 3.0 V and 2.44 V before the detector acts.

### Cited Findings
- **TX peak:** 340 mA (802.11b @21 dBm) and 283–291 mA (OFDM @18–19 dBm), rated at 100 % duty, 3.3 V, 25 °C. — [Datasheet v2.2 Table 5-7](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf)
- **Espressif-measured maxima in S3 modem sleep (160 MHz):**
  - DFS OFF: 235.8 / 267.2 / 259.7 mA (DTIM1/3/10)
  - DFS ON: 113.4–113.5 mA
  - Auto light sleep: ~120 mA
  - Sampling bandwidth was not stated.
  - Source: [ESP-IDF Low Power Wi-Fi (ESP32-S3)](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/api-guides/low-power-mode/low-power-mode-wifi.html)
- **Espressif schematic checklist (ESP32-S3):**
  - "the recommended power supply voltage is 3.3 V and the output current is no less than 500 mA"
  - "at least 10 μF capacitor at the main power entrance" with an ESD diode
  - "highly recommended to add a 10 μF capacitor" on VDD3P3, alongside 1 µF and others
  - 0.1 µF near VDD3P3_CPU/RTC
  - 0.1 µF + 1 µF near VDD_SPI ("do not add excessively large capacitors")
  - an LC filter on VDD3P3 whose inductor is rated ≥500 mA
  - CHIP_PU RC delay of 10 kΩ / 1 µF
  - It warns that during transmission "there may be a sudden increase in the current draw, causing power rail collapse".
  - For slow-ramping, battery-charging or unstable supplies it suggests a supervisor/reset IC with a threshold "around 3.0 V".
  - VDD_SPI at 3.3 V is fed from VDD3P3_RTC through a 14 Ω resistor, and VDD3P3_RTC must stay above 3.0 V for 3.3 V flash/PSRAM.
  - Source: [ESP32-S3 Hardware Design Guidelines, Schematic Checklist](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32s3/schematic-checklist.html)
- **Datasheet:** recommended VDD 3.0–3.6 V; single supply ≥500 mA. — [Datasheet v2.2 Table 5-2](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf)
- **IDF v4.4 Kconfig for the ESP32-S3 brownout detector:**
  - `ESP32S3_BROWNOUT_DET` defaults to y ("Hardware brownout detect & reset"), with default `ESP32S3_BROWNOUT_DET_LVL_SEL_7`.
  - Levels: 7 = **2.44 V**, 6 = 2.56 V, 5 = 2.67 V, 4 = 2.84 V, 3 = 2.98 V, 2 = 3.19 V, 1 = 3.30 V.
  - The help text says the levels are estimates and vary between chips: "The voltage levels here are estimates, more work needs to be done…"
  - Source: [esp-idf release/v4.4 components/esp32s3/Kconfig](https://github.com/espressif/esp-idf/blob/release/v4.4/components/esp32s3/Kconfig)
- **Arduino 2.0.14 prebuilt S3 config:** `CONFIG_ESP32S3_BROWNOUT_DET=y`, `CONFIG_ESP32S3_BROWNOUT_DET_LVL_SEL_7=y`, `CONFIG_ESP32S3_BROWNOUT_DET_LVL=7`. The level is compiled into the libs and cannot be changed through menuconfig in plain Arduino. — [arduino-esp32 2.0.14 sdkconfig (esp32s3)](https://github.com/espressif/arduino-esp32/blob/2.0.14/tools/sdk/esp32s3/sdkconfig)
- **IDF v4.4 brownout handler:** on chips without hardware brownout reset, an RTC ISR stalls the other CPU, sets reset reason `ESP_RST_BROWNOUT`, prints "Brownout detector was triggered" and calls `esp_restart_noos()`. If `SOC_BROWNOUT_RESET_SUPPORTED` is set, the hardware resets directly. — [esp-idf release/v4.4 components/esp_system/port/brownout.c](https://github.com/espressif/esp-idf/blob/release/v4.4/components/esp_system/port/brownout.c)

### Inferences
- **Burst duration (airtime estimate, not measured):**
  - A beacon or management frame at 1 Mbps (~100–300 bytes) takes ~1–2.5 ms.
  - A small TCP/WebSocket data frame at 54–72 Mbps takes ~50–100 µs plus preamble.
  - PA ramp and TX/RX turnaround add microseconds.
  - Over a full exchange (TX + ACK RX + retries), current stays elevated (~90 mA RX to ~340 mA TX) for roughly 1–5 ms per event.
  - **Practical bound:** steps of +250–320 mA over the ~30 mA floor, lasting ~0.1–3 ms, repeating at beacon/DTIM cadence in STA and every ~102 ms (beacon TX) in SoftAP. Connection, association, DHCP and scans produce clusters of such bursts lasting tens to hundreds of ms. A Wi-Fi scan or connect is the worst sustained case.
- **Brownout risk path for a Li-ion wearable:**
  - With the cell at ~3.4–3.6 V under load, an LDO with ~0.1–0.3 V dropout at 350 mA, plus cell internal resistance, plus a small battery's IR × 0.35 A, VDD can dip well below 3.3 V.
  - It typically has to reach ~2.44 V before level 7 resets the chip, so the more likely failure is silent misbehaviour between 3.0 V and 2.44 V rather than a clean reset.
  - Mitigations:
    - local bulk capacitance (≥10–22 µF close to the module; Espressif's minimum is 10 µF)
    - low-dropout regulator or buck-boost
    - lower TX power (see section 7)
    - a software low-battery cutoff above the dropout knee
  - The detector should stay enabled. Disabling it via the RTC register is a common community workaround that hides real supply problems (source not verified here).

### Gaps
- No oscilloscope or Joulescope trace of an ESP32-S3 TX burst (rise time, duration, ripple at VDD) was found in an authoritative source.
- The exact brownout threshold per chip is not specified; Espressif labels the levels as estimates. The hysteresis value was not found.
- Whether the S3 uses the ISR path or the hardware-reset path in IDF 4.4 (`SOC_BROWNOUT_RESET_SUPPORTED` for esp32s3) was not confirmed.

## 6. ADC2 (GPIO12 = ADC2_CH1) on ESP32-S3 while Wi-Fi is active

### Takeaway
- **The datasheet says it is not supported:** "ADC2_CH… cannot be used with Wi-Fi simultaneously."
- **IDF 4.4 still lets the read run:** on S3 there is no software lock, and a hardware arbiter gives Wi-Fi's power-detect (PWDET) priority. A read preempted by Wi-Fi returns `ESP_ERR_INVALID_STATE` with raw = -1.
- **Arduino 2.0.14 masks the failure:** `analogRead()` logs a misleading "ADC2 not initialized yet" and returns 0xFFFF, and `analogReadMilliVolts()` converts that into a bogus high voltage rather than 0.
- **Result:** battery readings on GPIO12 can be intermittently garbage while Wi-Fi is on.
- **Fixes:**
  - move the sense line to an ADC1 pin (GPIO1–10), or
  - validate and retry (reject values above the plausible range, take the median of several reads), or
  - read only while Wi-Fi is stopped or idle.

### Cited Findings
- **Datasheet §4.2.2.1 (SAR ADC):** "Please note that the ADC2_CH… analog functions … cannot be used with Wi-Fi simultaneously." Table 2-8 maps GPIO11–GPIO20 to ADC2_CH0–CH9, so **GPIO12 = ADC2_CH1**. — [Datasheet v2.2 §4.2.2.1, Table 2-8](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf)
- **Errata [ADC-183], v0.0–v0.2, no fix scheduled:** "The Digital Controller (DMA) of SAR ADC2 Cannot Work." Workaround: use the RTC controller (one-shot). The errata list has no item about ADC2 one-shot with Wi-Fi. — [ESP32-S3 Errata descriptions](https://docs.espressif.com/projects/esp-chip-errata/en/latest/esp32s3/03-errata-description/index.html)
- **IDF v4.4.7 ADC docs (ESP32-S3):**
  - "Since the ADC2 module is also used by the Wi-Fi, reading operation of adc2_get_raw() may fail between esp_wifi_start() and esp_wifi_stop(). Use the return code to see whether the reading is successful."
  - Return codes: `ESP_ERR_TIMEOUT` (in use by another controller) and `ESP_ERR_INVALID_STATE` (retry).
  - ADC2 continuous mode is unsupported on S3. The S3 ADC "can be sensitive to noise"; a 100 nF bypass capacitor and multisampling are recommended.
  - Source: [ESP-IDF v4.4.7 ADC (ESP32-S3)](https://docs.espressif.com/projects/esp-idf/en/v4.4.7/esp32s3/api-reference/peripherals/adc.html)
- **IDF v4.4 source, ESP32-S3:**
  - `SARADC2_TRY_ACQUIRE()` is `(0)`, with the comment "WIFI controller and rtc controller have independent parameter configuration", so there is no Wi-Fi lock and no `ESP_ERR_TIMEOUT` on S3.
  - `adc2_get_raw()` sets the controller to the arbiter (`ADC_LL_CTRL_ARB`). If `adc_hal_convert()` fails, it sets `adc_value = -1` and returns `*raw_out = adc_value`.
  - Source: [esp-idf release/v4.4 components/driver/adc_common.c](https://github.com/espressif/esp-idf/blob/release/v4.4/components/driver/adc_common.c)
- **Default arbiter:** `ADC_ARB_MODE_FIX` with `.rtc_pri = 1, .dig_pri = 0, .pwdet_pri = 2`, so Wi-Fi PWDET has the highest priority. — [esp-idf release/v4.4 components/hal/include/hal/adc_types.h](https://github.com/espressif/esp-idf/blob/release/v4.4/components/hal/include/hal/adc_types.h)
- **Preemption flag:** the S3 raw-data flag 2 means "The data is invalid. The current controller process was interrupted by a higher priority controller." `adc_hal_convert()` returns `ESP_ERR_INVALID_STATE` when the flag is non-zero. — [esp-idf release/v4.4 hal/esp32s3/include/hal/adc_ll.h](https://github.com/espressif/esp-idf/blob/release/v4.4/components/hal/esp32s3/include/hal/adc_ll.h); [hal/adc_hal.c](https://github.com/espressif/esp-idf/blob/release/v4.4/components/hal/adc_hal.c)
- **Arduino 2.0.14 `__analogRead()`:** on an `adc2_get_raw()` error it maps `ESP_ERR_INVALID_STATE` to the log "ADC2 not initialized yet" and `ESP_ERR_TIMEOUT` to "ADC2 is in use by Wi-Fi". In both cases it then returns `mapResolution(value)`, where `value` is the -1 written by the driver. `__analogReadMilliVolts()` passes that reading straight to `esp_adc_cal_raw_to_voltage()` without checking the error. — [arduino-esp32 2.0.14 esp32-hal-adc.c](https://github.com/espressif/arduino-esp32/blob/2.0.14/cores/esp32/esp32-hal-adc.c)
- **Community reports:**
  - Meshtastic: the S3 "doesn't seem to suffer from the same issue as ESP32" (classic ESP32 returns `ESP_ERR_TIMEOUT` whenever Wi-Fi is on), but readings can fail while Wi-Fi is transmitting or receiving. — [meshtastic/firmware #3131](https://github.com/meshtastic/firmware/issues/3131)
  - An esp32.com thread on the S3 ADC2 hardware limitation reports unstable results. — [esp32.com "esp32-S3 ADC2 hardware limitation workaround"](https://esp32.com/viewtopic.php?p=111599)
  - Classic ESP32 users see "ESP_ERR_TIMEOUT: ADC2 is in use by Wi-Fi" and fix it by moving to ADC1. — [PlatformIO community thread](https://community.platformio.org/t/esp-err-timeout-adc2-is-in-use-by-wi-fi-only-with-platformio/28539)
- **Newer IDF (5.x/6.x):** the one-shot docs say `adc_oneshot_read()` "has provided protection between the Wi-Fi driver and ADC oneshot mode driver". — [ESP-IDF v6.0.1 ADC oneshot (ESP32-S3)](https://docs.espressif.com/projects/esp-idf/en/v6.0.1/esp32s3/api-reference/peripherals/adc/adc_oneshot.html)

### Inferences
- **Expected behaviour in Vincy:**
  - Most reads every 10 s will succeed, because Wi-Fi is mostly asleep in modem sleep.
  - A read that collides with a beacon RX, a TX, or PHY calibration/power-detect returns raw = -1, which becomes 65535 after the uint16 cast.
  - `analogReadMilliVolts()` then reports an impossibly high mV.
  - Collision probability is higher in SoftAP mode, where the radio is always on.
- **Defensive firmware:**
  - Discard readings outside the divider's physical range.
  - Take the median of 3–5 reads.
  - Optionally retry on the error log path.
  - Best of all, use an ADC1 pin (GPIO1–GPIO10) for VBAT sense in the next hardware revision. This depends on the Waveshare board's routing; the board-level researcher should confirm whether its VBAT divider is hard-wired to GPIO12.
- **Calibration caveat:** `analogReadMilliVolts()` calls `esp_adc_cal_characterize()` on every call. This is a small CPU cost and not a power issue.

### Gaps
- No quantitative failure rate (percentage of corrupted ADC2 reads under STA modem sleep vs SoftAP) was found for the S3.
- No official Espressif statement was found that reconciles the datasheet's "cannot be used" with the arbiter-based driver behaviour on S3.

## 7. Effect of Wi-Fi TX power reduction (WiFi.setTxPower)

### Takeaway
No ESP32-S3 measurement of current versus TX power was found. The datasheet's BLE TX table for the same RF front-end shows peak current falling from 335 mA at +21 dBm to 193 mA at +9 dBm and 176 mA at 0 dBm. Lowering Wi-Fi TX power should therefore cut **peak** current substantially, roughly 40 % at ~9 dBm (inferred). It changes the **average** in STA modem sleep only marginally, because TX duty is tiny. In SoftAP, the beacon TX share (~5 mA) would shrink correspondingly.

### Cited Findings
- **Arduino 2.0.14 `wifi_power_t` enum** (units of 0.25 dBm, passed to `esp_wifi_set_max_tx_power()`):
  - `WIFI_POWER_19_5dBm = 78`, `WIFI_POWER_19dBm = 76`, `WIFI_POWER_18_5dBm = 74`, `WIFI_POWER_17dBm = 68`
  - `WIFI_POWER_15dBm = 60`, `WIFI_POWER_13dBm = 52`, `WIFI_POWER_11dBm = 44`
  - `WIFI_POWER_8_5dBm = 34`, `WIFI_POWER_7dBm = 28`, `WIFI_POWER_5dBm = 20`
  - `WIFI_POWER_2dBm = 8`, `WIFI_POWER_MINUS_1dBm = -4`
  - Source: [arduino-esp32 2.0.14 WiFiGeneric.h](https://github.com/espressif/arduino-esp32/blob/2.0.14/libraries/WiFi/src/WiFiGeneric.h)
- `WiFi.setTxPower()` returns `esp_wifi_set_max_tx_power(power) == ESP_OK`. — [arduino-esp32 2.0.14 WiFiGeneric.cpp](https://github.com/espressif/arduino-esp32/blob/2.0.14/libraries/WiFi/src/WiFiGeneric.cpp)
- Prebuilt Arduino 2.0.14 S3: `CONFIG_ESP_PHY_MAX_WIFI_TX_POWER=20` (dBm). — [arduino-esp32 2.0.14 sdkconfig (esp32s3)](https://github.com/espressif/arduino-esp32/blob/2.0.14/tools/sdk/esp32s3/sdkconfig)
- **Datasheet current vs output power, same chip:**
  - Wi-Fi TX: 340 mA @21 dBm (11b) vs 283–291 mA @18–19 dBm (OFDM).
  - BLE TX: 335 mA @21 dBm, 193 mA @9 dBm, 176 mA @0 dBm, 116 mA at the lowest listed setting (minus sign likely lost; see section 1).
  - Source: [Datasheet v2.2 Tables 5-7, 5-8](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf)
- Community answers recommend lowering TX power or CPU frequency in AP mode, without numbers. — [esp32.com t=23233](https://esp32.com/viewtopic.php?t=23233)

### Inferences
- **Peak reduction:** for brownout margin, setting `WIFI_POWER_8_5dBm` to `WIFI_POWER_11dBm` would plausibly cut Wi-Fi TX peaks from ~300–340 mA to roughly ~190–220 mA. This is a proxy taken from the BLE PA curve and must be bench-verified.
- **Range:** a wrist device near the user's phone or router usually works fine at ~8–11 dBm, but link margin drops by ~10 dB. Weak links can force lower PHY rates and retries, lengthening TX bursts and partly offsetting the savings.
- **Average in STA modem sleep:** savings likely <1 mA, since TX airtime is ≪1 %.
- **Average in SoftAP:** the beacon share might drop from ~5–7 mA to ~3–4 mA. This is a minor change compared with the ~90 mA RX floor, which TX power does not affect.

### Gaps
- No measured ESP32 or ESP32-S3 current-vs-`setTxPower` data (peak or average) from Espressif or a reputable bench source was found.

## 8. BLE on ESP32-S3: currents for a future migration

### Takeaway
- **Espressif's typical figures for an S3 BLE power-save example:** modem sleep **17.9 mA**, light sleep **3.3 mA** (main XTAL) or **230 µA** (32 kHz XTAL), max **240 mA**.
- **Why Vincy cannot reach the light-sleep figures:** continuous I2S plus FFT keeps the CPU awake.
- **Realistic BLE-era floor:** the CPU floor at 80 MHz (~25–32 mA) plus small BLE event overhead.
- **The big win is eliminating SoftAP** (~100–130 mA → ~30 mA, roughly 3–4× autonomy in that mode). The gain over Wi-Fi STA modem sleep is only a few mA plus lower peaks.

### Cited Findings
- **ESP-IDF NimBLE `power_save` example README, "Typical current consumption with management enabled", ESP32-S3:**
  - Max current: **240 mA**
  - Modem sleep: **17.9 mA**
  - Light sleep (main XTAL): **3.3 mA**
  - Light sleep (32 kHz XTAL): **230 µA**
  - The sample run prints "CPU_MAX: 160, APB_MAX: 80, APB_MIN: 40, Light sleep: ENABLED".
  - It requires power management, tickless idle, BT modem sleep (Mode 1) and PHY MAC/BB power-down.
  - Same table for comparison: ESP32 14.1 mA modem sleep / 1.9 mA light sleep; ESP32-C3 12 mA / 2.3 mA / 140 µA; ESP32-C6 22 mA / 3.3 mA / 34 µA.
  - Source: [esp-idf examples/bluetooth/nimble/power_save/README.md](https://github.com/espressif/esp-idf/blob/master/examples/bluetooth/nimble/power_save/README.md)
- **ESP-IDF BLE low-power guide (ESP32-S3):** gives no advertising or connected averages. It warns that keeping the main XTAL powered in light sleep raises current, and that falling back to the main XTAL when no 32 kHz crystal is detected "may lead to unexpected current consumption". — [ESP-IDF Low Power Mode BLE (ESP32-S3)](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/api-guides/low-power-mode/low-power-mode-ble.html)
- **IDF v4.4 PM guide:** with BT modem sleep the APB lock is released while the radio is off, but `ESP_PM_NO_LIGHT_SLEEP` is still held from controller enable to disable. — [ESP-IDF v4.4.7 Power Management (ESP32-S3)](https://docs.espressif.com/projects/esp-idf/en/v4.4.7/esp32s3/api-reference/system/power_management.html)
- **BLE radio, datasheet:** TX 176 mA @0 dBm, 193 mA @9 dBm, 335 mA @21 dBm; RX 93 mA (100 % duty). — [Datasheet v2.2 Table 5-8](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf)
- **Community, Seeed forum (Arduino, 4 dBm, advertise 10×/s then sleep 59 s):** measured XIAO ESP32-C3/C6/S3 against MG24 and nRF52840. Concluded that ESP32 boards are "not suitable for BLE projects with low current consumption" and that the nRF52840 is "by far the best". The numeric values are only in chart images and could not be extracted. — [Seeed Studio forum thread 287847](https://forum.seeedstudio.com/t/ble-advertising-current-comparison-esp32c3-c6-s3-mg24-nrf52840/287847)

### Inferences
- **Equal-CPU comparison:** Espressif's Wi-Fi STA modem sleep + DFS is 19.5–20.7 mA; BLE modem sleep is 17.9 mA (DFS 160/40 implied). At equal CPU settings, BLE saves only ~2–3 mA over Wi-Fi STA, plus the beacon-driven RX wake-ups.
- **For Vincy (80 MHz fixed, I2S lock, no PM):** BLE connected-idle at a ~100–500 ms connection interval should add only ~0.5–2 mA on top of the ~31 mA CPU floor. This is inferred from ~1–2 ms events at ~100–180 mA. Expected average **~30–34 mA vs ~33–38 mA** for Wi-Fi STA.
- **Main benefits of the migration:**
  - no SoftAP fallback, about **−70 to −100 mA** in that mode
  - lower radio peaks (~176–193 mA at 0–9 dBm vs ~290–340 mA for Wi-Fi), which eases brownout risk
  - no ADC2/Wi-Fi conflict, though the IDF 4.4 arbiter also involves PWDET for BT; unverified
- **Larger gains would need the audio front end off the main CPU,** using an LP core or ULP VAD with wake-on-sound. Only then could light sleep be used: ~3.3 mA with main XTAL, ~0.23 mA plus PSRAM 0.14 mA with a 32 kHz XTAL.

### Gaps
- No numeric ESP32-S3 BLE advertising or connected average (at a given interval) was found from a primary source. Espressif's table gives only mode-level typicals without intervals.
- Whether the Waveshare ESP32-S3-Touch-LCD-1.47 has a 32 kHz crystal was not checked here; it determines whether 230 µA or 3.3 mA applies in light sleep.

## 9. Synthesis: SoC + radio current budget for the current Vincy firmware

### Takeaway
SoC+radio planning figures for the current firmware:

| Mode | Estimated average | Conservative figure | Peaks |
|---|---|---|---|
| STA, min modem sleep, 80 MHz, continuous I2S + FFT, idle WebSocket | ~33–38 mA | 40–45 mA | ~250–340 mA, ms-scale |
| SoftAP fallback | ~95–130 mA | — | same TX peaks, at least every ~102 ms |

PM, DFS and auto light sleep give ≈0 savings in this firmware. PSRAM adds an unknown, probably small, active current; budget +2–5 mA.

### Cited Findings
- **STA baseline (160 MHz, no DFS):** 38.2–40.1 mA average, 37.8–37.9 mA floor, 236–267 mA max. — [ESP-IDF Low Power Wi-Fi (ESP32-S3)](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/api-guides/low-power-mode/low-power-mode-wifi.html)
- **CPU scaling 160 → 80 MHz (WAITI):** 27.6 → 22.0 mA (Typ1) and 42.3 → 36.1 mA (Typ2). — [Datasheet v2.2 Table 5-9](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf)
- **Radio:** RX 88–91 mA; TX 283–340 mA at 18–21 dBm. — [Datasheet v2.2 Table 5-7](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf)
- **Supply:** ≥500 mA capable; ≥10 µF bulk; brownout default ≈2.44 V. — [Schematic Checklist](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32s3/schematic-checklist.html); [esp-idf v4.4 esp32s3 Kconfig](https://github.com/espressif/esp-idf/blob/release/v4.4/components/esp32s3/Kconfig)

### Inferences

**Worked STA estimate (SoC+radio):**

| Component | Current |
|---|---|
| 80 MHz floor | ≈31–33 mA |
| FFT duty | +~1 mA |
| DTIM beacons | +0.3–2.3 mA |
| WebSocket | +<0.1 mA |
| ADC every 10 s | ≈0 |
| PSRAM margin | +2–5 mA (unverified) |
| **Total** | **≈34–41 mA; use 40 mA nominal** |

**SoftAP estimate:**

| Component | Current |
|---|---|
| RX floor | ≈88–91 mA |
| CPU / peripherals | +~5–15 mA |
| Beacons | +~5–7 mA |
| Phone traffic | +a few mA |
| **Total** | **≈100–130 mA; use 120 mA nominal** |

**Autonomy arithmetic for the report writer:** hours ≈ usable_mAh / (I_SoC+radio + I_board), with I_board = display, backlight, motor average, LDO quiescent and any USB-UART. At 3.3 V, 40 mA is ≈0.13 W and 120 mA is ≈0.40 W at the regulator output. The battery-side current depends on the regulator type (LDO: battery current ≈ load current; buck: scaled by V_out/(V_bat × η)).

**Brownout:** the SoC alone can pull ~350 mA for milliseconds. Add the motor's inrush and the backlight if they coincide. The rail must hold ≥3.0 V through the regulator dropout and battery IR at the lowest cell voltage the firmware allows. Otherwise expect instability well before the 2.44 V BOD reset.

**Priority levers, ranked by expected mA saved:**
1. Avoid or limit SoftAP time (−60 to −90 mA while in that mode).
2. Migrate to BLE (removes SoftAP, lowers peaks).
3. Lower TX power (peaks only).
4. Keep CPU at 80 MHz on a single core, with hot code in IRAM.
5. Raise DTIM / Max Modem (≤1–2 mA).
6. PM / DFS / light sleep (≈0, because of the I2S lock and continuous listening).

### Gaps
- A bench measurement of this exact firmware on the Waveshare board (PPK2 or Joulescope at the 3.3 V rail, STA vs SoftAP, PSRAM on vs off, TX power 19.5 vs 8.5 dBm) is needed to replace the inferred ranges. No published measurement matches this configuration.
- Board-level consumers (LCD/backlight, LDO quiescent, charger, USB bridge) are outside this note.
- A low-quality web guide claims ESP32 TX bursts peak around 240 mA and gives "real board" modem-sleep figures of 25–40 mA without method. It is not used for numbers here. — [hubble.com ESP32 power modes guide](https://hubble.com/community/guides/esp32-power-modes-explained-what-the-datasheet-tells-you-and-what-it-doesn-t/)
- A GitHub issue reports ~220 mA with Wi-Fi inactive and ~600 mA with Wi-Fi active on an ESP32-S3-Zero product. These are board-level figures with unknown other loads, so they are an outlier and not used. — [Builty/TonexOneController #120](https://github.com/Builty/TonexOneController/issues/120)
