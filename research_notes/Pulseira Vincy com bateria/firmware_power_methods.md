# Firmware-level power reduction and bench validation for an always-listening ESP32-S3 sound classifier (Vincy bracelet)

Scope reminder: Arduino-ESP32 core 2.0.14 (ESP-IDF 4.4.x) today, IDF 5.x / core 3.x considered. INMP441 on I2S RX at 16 kHz, 256-frame hop (16 ms), 512-pt float FFT, rule classifier, ERM via LEDC, ST7789-class LCD (backlight on LEDC), Wi-Fi STA modem sleep + WebSocket server (SoftAP fallback), CPU fixed at 80 MHz. Firmware facts below come from the repo (`02_FIRMWARE/pulseira`): `config.h` has `TAXA_AMOSTRAGEM 16000`, `PASSO_QUADRO 256`, `CPU_MHZ 80`; `audio.h` uses legacy `i2s_driver_install` with `dma_buf_count = 4`, `dma_buf_len = PASSO_QUADRO`; `rede.h` calls `WiFi.setSleep(true)` (= WIFI_PS_MIN_MODEM); `tela.h` drives the backlight with `ledcSetup(CANAL_LUZ, 5000, 8)`; there is no `setTxPower`, no brownout/battery logic, no `esp_pm` call.

---

## 1. Automatic light sleep / DFS while I2S RX runs continuously and Wi-Fi stays connected

### Takeaway
No. While an I2S channel is running the driver holds a PM lock (`ESP_PM_APB_FREQ_MAX` for APB/PLL-derived clocks, `ESP_PM_NO_LIGHT_SLEEP` for APLL), so the chip can neither enter automatic light sleep nor drop the CPU below 80 MHz. Espressif's impressive "auto light sleep + Wi-Fi" figures (0.9–2.5 mA) therefore do not apply to an always-listening device. In addition, the precompiled Arduino-ESP32 2.0.14 libraries are built with `CONFIG_PM_ENABLE` off, so `esp_pm_configure()` is not even available without rebuilding the IDF libraries. For Vincy, which is already fixed at 80 MHz, enabling PM would bring essentially no benefit. It is not worth the toolchain effort for students.

### Cited Findings
- DFS and auto light sleep require `CONFIG_PM_ENABLE` at build time plus `esp_pm_configure()` with `max_freq_mhz`, `min_freq_mhz` and `light_sleep_enable`. Auto light sleep also needs `CONFIG_FREERTOS_USE_TICKLESS_IDLE`; without it `esp_pm_configure()` returns `ESP_ERR_NOT_SUPPORTED`. — [ESP-IDF Power Management, ESP32-S3](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/power_management.html)
- Lock semantics on ESP32-S3: `ESP_PM_APB_FREQ_MAX` requests APB at its maximum, 80 MHz on the S3. With only that lock held, the CPU runs at 80 MHz, and light sleep is entered only when no locks are held. `ESP_PM_NO_LIGHT_SLEEP` prevents automatic light sleep. — [ESP-IDF Power Management, ESP32-S3](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/power_management.html)
- These drivers hold `ESP_PM_APB_FREQ_MAX` per transaction: SPI master, I2C, I2S and SDMMC. Wi-Fi holds it from `esp_wifi_start()` to `esp_wifi_stop()` and releases it only while the radio is off in modem sleep. Bluetooth releases the APB lock with modem sleep but "`ESP_PM_NO_LIGHT_SLEEP` is still held". LEDC and UART are not mentioned. — [ESP-IDF Power Management, ESP32-S3](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/power_management.html)
- In the I2S driver docs (IDF 5.x), PM may stop or alter the I2S source clock before light sleep and corrupt data. The driver therefore takes `ESP_PM_APB_FREQ_MAX` for an APB source clock or `ESP_PM_NO_LIGHT_SLEEP` for APLL. The lock is acquired in `i2s_channel_enable()` and released in `i2s_channel_disable()`, so it is held for the whole time the channel runs. — [ESP-IDF I2S driver, ESP32-S3](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/peripherals/i2s.html)
- Source confirms `esp_pm_lock_acquire(handle->pm_lock)` in `i2s_channel_enable` and release in `i2s_channel_disable`. The lock is created "in i2s_set_clock according to clock source". — [esp-idf release/v5.3 i2s_common.c](https://github.com/espressif/esp-idf/blob/release/v5.3/components/esp_driver_i2s/i2s_common.c)
- In light sleep, "peripherals are clock gated, and interrupts (from GPIOs and internal peripherals) will not be generated". — [ESP-IDF Power Management, ESP32-S3](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/power_management.html)
- Forum (esp32.com): a user wanted to light-sleep during I2S/PDM DMA capture. A regular replied that light sleep gates clocks and puts internal RAM into retention, so DMA cannot run. No working configuration was found. — [esp32.com thread](https://esp32.com/viewtopic.php?p=127468) (forum opinion, not official; consistent with the lock design above)
- Espressif ESP32-S3 Wi-Fi STA averages, measured in a shielded box at 160 MHz (best case, no peripherals running):
  - Modem sleep without DFS: 40.1 / 38.7 / 38.2 mA at DTIM 1 / 3 / 10, with a minimum of about 37.8–37.9 mA.
  - Modem sleep + DFS: 20.7 / 19.9 / 19.5 mA, minimum 15.0 mA.
  - Auto light sleep: 2.45 / 1.33 / 0.93 mA, minimum 0.28 mA, peaks about 120 mA.
  - Deep sleep: 6.8–6.9 µA.

  "The Wi-Fi task requests the ESP_PM_CPU_FREQ_MAX power lock." — [ESP-IDF Low Power Mode in Wi-Fi Scenarios, ESP32-S3](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-guides/low-power-mode/low-power-mode-wifi.html)
- Local primary evidence: the Arduino-ESP32 2.0.14 precompiled S3 SDK config (`Arduino15/packages/esp32/hardware/esp32/2.0.14/tools/sdk/esp32s3/sdkconfig` on the user's machine) contains these settings:
  - `# CONFIG_PM_ENABLE is not set`, and no `CONFIG_FREERTOS_USE_TICKLESS_IDLE` line.
  - `CONFIG_FREERTOS_HZ=1000`, `CONFIG_ESP32S3_DEFAULT_CPU_FREQ_MHZ=240`, `# CONFIG_ESP_WIFI_SLP_IRAM_OPT is not set`.
  - `# CONFIG_ESP_WIFI_STA_DISCONNECTED_PM_ENABLE is not set`, `CONFIG_BT_BLUEDROID_ENABLED=y` (NimBLE not set).
  - `CONFIG_ESP32S3_BROWNOUT_DET=y`, `CONFIG_ESP32S3_BROWNOUT_DET_LVL=7`, `CONFIG_ESP_PHY_MAX_WIFI_TX_POWER=20`.

  (inspected directly in this session)
- Arduino core 3.x lib builder (master): `configs/defconfig.common` sets neither `CONFIG_PM_ENABLE` nor `CONFIG_FREERTOS_USE_TICKLESS_IDLE`, and enables NimBLE (`CONFIG_BT_NIMBLE_ENABLED=y`, `CONFIG_BT_BLUEDROID_ENABLED=n`). — [esp32-arduino-lib-builder defconfig.common](https://github.com/espressif/esp32-arduino-lib-builder/blob/master/configs/defconfig.common)
- Users who tried auto light sleep from Arduino got `ESP_ERR_NOT_SUPPORTED`. Adding config flags to an Arduino-only build does not help because the IDF is linked as precompiled binaries. The workaround was Arduino-as-an-IDF-component with a custom sdkconfig. — [PlatformIO community: ESP32 Auto Light Sleep (arduino-IDF)](https://community.platformio.org/t/esp32-auto-light-sleep-arduino-idf/13676)

### Inferences
- With I2S RX always enabled, PM could at most run DFS between 80 MHz (forced by the APB lock) and a higher max. Vincy already runs at a fixed 80 MHz, so the expected saving is about 0 mA. Light sleep is impossible without stopping I2S, which breaks "never miss a sound".
- The Espressif 2.45 mA auto light sleep figure must not be used in Vincy's battery budget. The relevant reference is the modem-sleep-without-DFS row (about 38–40 mA at 160 MHz), scaled down for 80 MHz (see section 2).
- Paths to enable PM if ever needed: (a) ESP-IDF + arduino-esp32 as a component with a custom sdkconfig; (b) rebuild with esp32-arduino-lib-builder; (c) PlatformIO forks that recompile the SDK. All are a significant toolchain jump for a student team and give no gain while I2S runs continuously. Not recommended for this project.
- `CONFIG_ESP_WIFI_STA_DISCONNECTED_PM_ENABLE` is off in 2.0.14. When the STA is disconnected (router lost, reconnect loop), the radio probably cannot use power save and stays in RX/scan. That would be a high-current state the test matrix must capture (inferred from the option name; verify by measurement).

### Gaps
- Not verified: whether an IDF 5.x I2S channel clocked from XTAL on the S3 takes a different lock type. The lock-type selection code (`i2s_set_clock`) was not read. It does not change the conclusion, because light sleep would still gate the I2S/DMA clocks.
- No published measurement found of an ESP32-S3 running continuous I2S capture plus Wi-Fi modem sleep. Vincy must measure it.
- Not checked whether per-target lib-builder configs (e.g., `defconfig.esp32s3`) enable PM in core 3.x.

---

## 2. CPU frequency, idle (WAITI), batching, DMA buffer size and sample rate

### Takeaway
The CPU workload is tiny. A 512-point float FFT takes about 0.56 ms of every 16 ms at 80 MHz (about 3.5% duty), so the chip spends more than 90% of its time in WAITI idle. That idle current at 80 MHz, about 22 mA (all peripheral clocks off) to about 36 mA (all on), dominates. Batching, bigger DMA buffers, fixed-point FFT or a lower sample rate each save well under 1 mA. The real levers are:
- Make sure nothing busy-waits, so the CPU can sit in WAITI.
- Stay at 80 MHz, which saves about 6 mA versus 160 MHz and about 11 mA versus 240 MHz at idle.

### Cited Findings
- ESP32-S3 Modem-sleep current (CPU on, radio clock-gated), Typ1 = all peripheral clocks disabled, Typ2 = all peripheral clocks enabled, 3.3 V, 25 °C. — [ESP32-S3 Datasheet v2.2, Table 5-9](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf)

  | CPU clock | WAITI, both cores idle (Typ1 / Typ2) | Single core running 32-bit instructions (Typ1 / Typ2) |
  |---|---|---|
  | 40 MHz | 13.2 / 18.8 mA | 16.2 / 21.8 mA |
  | 80 MHz | 22.0 / 36.1 mA | 28.4 / 42.6 mA |
  | 160 MHz | 27.6 / 42.3 mA | 39.9 / 54.6 mA |
  | 240 MHz | 32.9 / 47.6 mA | 51.2 / 65.9 mA |

  Dual-core 128-bit at 240 MHz reaches 91.7 / 107.9 mA. Accessing flash can add current, about 10 mA for an 80 Mbit/s flash in 2-line SPI mode. Parts with in-package PSRAM (S3R2/R8/R8V…) "might be higher".
- ESP32-S3 Light-sleep is 240 µA, and Deep-sleep with only RTC memory powered is 7 µA. — [ESP32-S3 Datasheet v2.2, Table 5-10](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf)
- esp-dsp cycle counts on ESP32-S3:

  | Function | Points | Optimized S3 | ANSI C |
  |---|---|---|---|
  | `dsps_fft2r_fc32` | 512 | 44,594 cycles | 79,978 cycles |
  | `dsps_fft2r_sc16` (16-bit fixed point) | 512 | 7,294 cycles | n/a |
  | `dsps_fft4r_fc32` | 1024 | 64,482 cycles | n/a |

  — [ESP-DSP Benchmarks](https://docs.espressif.com/projects/esp-dsp/en/latest/esp-dsp-benchmarks.html)
- Arduino `setCpuFrequencyMhz()` accepts 240, 160 and 80 for all XTAL types, and 40, 20 or 10 for a 40 MHz XTAL. — local `cores/esp32/esp32-hal-cpu.h`, arduino-esp32 2.0.14 (inspected in this session)
- Wi-Fi holds `ESP_PM_APB_FREQ_MAX`, an 80 MHz APB, whenever the radio is active. — [ESP-IDF Power Management, ESP32-S3](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/power_management.html)
- I2S DMA sizing (IDF 5.x):
  - `dma_buffer_size = dma_frame_num × slot_num × slot_bit_width/8`, with a maximum of 4092 bytes per DMA buffer.
  - Interrupt interval = `dma_frame_num / sample_rate`.
  - `dma_desc_num` must exceed polling cycle / interrupt interval.
  - `i2s_channel_read()` blocks until the buffer is filled or the timeout expires.

  — [ESP-IDF I2S driver, ESP32-S3](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/peripherals/i2s.html)

### Inferences
- **FFT duty cycle.** 44,594 cycles at 80 MHz is about 0.56 ms per 16 ms hop, roughly 3.5% duty (ANSI: about 1.0 ms, 6%). The active-versus-WAITI delta at 80 MHz is about 6.4 mA (Typ1), so FFT processing costs about 0.2–0.4 mA on average. Even if the window, magnitude and classifier triple that, it stays under about 1.2 mA.
  - Batching frames, lowering the sample rate to 8 kHz, or switching to the `sc16` FFT (6× fewer cycles) can save at most this fraction of a mA. These are not worth any risk to detection quality.
  - Caveat: if the code uses double-precision math (e.g., older arduinoFFT defaults), the S3 FPU is single-precision only and the cost would be many times higher. Check that `float`/esp-dsp is used.
- **Idle.** Blocking on `i2s_read(..., portMAX_DELAY)` lets FreeRTOS run the idle task, which executes WAITI. The datasheet's "WAITI (dual core idle)" row is exactly that state. The real risk is any loop that polls without blocking, for example a WebSocket `loop()` called in a tight `while` with `delay(0)` or `yield()`, or a second task spinning. Such a loop keeps a core in the "running" row, about +6.4 mA at 80 MHz.
  - Verify with the bench meter: compare current with the app idle against the same build with a deliberate busy loop.
  - Alternatively, use FreeRTOS run-time stats (`CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS`). This is likely not enabled in the Arduino precompiled config, so it is unverified there.
- **CPU frequency.** 80 MHz is the right fixed setting. Wi-Fi needs the 80 MHz APB while the radio is active, and the PM docs show 80 MHz as the floor whenever an APB lock is held. Going from 80 down to 40 MHz would save about 9 mA (Typ1) but is incompatible with Wi-Fi active periods and with the I2S APB lock. Going up to 160 or 240 MHz costs about +5.6 or +10.9 mA (Typ1) at idle.
- **DMA buffers.** Today the config is 4 × 256 frames at 16 kHz, so one interrupt every 16 ms (62.5 per second). Increasing `dma_buf_len` to 1023 frames would cut this to about 16 interrupts per second. Each interrupt costs only microseconds, so the saving is negligible. Larger buffers mainly add latency and robustness against Wi-Fi/LCD stalls, which is useful for "never miss sound" but not for power.
- **Expected chip-only baseline for Vincy.** About 22–36 mA (80 MHz WAITI, depending on how many peripheral clocks are on: I2S, SPI, LEDC, GDMA are on), plus Wi-Fi modem-sleep overhead (section 4), plus board loads. This is an estimate to be replaced by measurement.

### Gaps
- No measured data was found for the INMP441 supply current at 16 kHz, or for its start-up time after the clock resumes. Those figures belong in the datasheet and should be taken from the hardware research notes.
- The real Typ1/Typ2 mix for Vincy's specific set of enabled peripherals is unknown. It can only be measured.

---

## 3. "Wake on sound" architectures (energy gating, ULP-RISC-V + analog mic, external comparator, wake-on-sound mics)

### Takeaway
Only hardware wake-on-sound lets the S3 actually sleep, which saves tens of mA. The options are:
- an analog envelope detector plus comparator into an EXT1/GPIO wake;
- a ULP-sampled analog envelope;
- a dedicated wake-on-sound MEMS mic.

All of them miss the first part of an event, from tens of ms up to roughly 100 ms or more (estimate, not measured): light-sleep wake, I2S restart and INMP441 settling. Detection sensitivity then depends on an analog threshold. A pure software energy gate (skip the FFT when RMS is low) is easy but saves under 1 mA, because the FFT is already cheap. Given the "never miss sounds" requirement, keep continuous I2S for the competition prototype and document wake-on-sound as future work.

### Cited Findings
- Light sleep on ESP32-S3 is 240 µA (chip). In deep sleep with the ULP-RISC-V powered on, the chip draws 190 µA (ULP-FSM: 170 µA). The "ULP sensor-monitored pattern" averages 18 µA. — [ESP32-S3 Datasheet v2.2, Table 5-10](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf)
- In light sleep, GPIO and internal-peripheral interrupts are not generated. EXT0/EXT1 GPIO wake sources can still wake the chip. — [ESP-IDF Power Management, ESP32-S3](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/power_management.html)
- The ESP-IDF ULP RISC-V example reads an ADC channel, compares it with a threshold and wakes the main CPU. The ULP runs periodically from an RTC timer. — [ESP-IDF ULP Coprocessor Programming, ESP32-S3](https://docs.espressif.com/projects/esp-idf/en/v5.3.1/esp32s3/api-reference/system/ulp.html); [esp32.com: RISC-V ULP ADC readings are off](https://esp32.com/viewtopic.php?p=154276)
- Users report reliability problems with ULP ADC reads (wrong values, hangs, 4095 readings around wake). — [esp32.com thread](https://esp32.com/viewtopic.php?p=154276); [arduino-esp32 discussion #11599](https://github.com/espressif/arduino-esp32/discussions/11599); [esp32.com: ADC1 returns 4095 from ULP](https://esp32.com/viewtopic.php?p=68261) (forum reports, mixed chip variants)
- Vesper VM1010 piezo MEMS mic with a "Wake on Sound" mode: 7–14 µA supply current at VDD ≤ 1.8 V while listening. It wakes the system when sound crosses a threshold. — [VM1010 datasheet (Mouser)](https://www.mouser.com/datasheet/2/960/vesper_tech_06182019_VM1010-1605563.pdf)
- VM3011 is a digital (PDM) successor with adaptive "ZeroPower Listening". Its ZPL current rises in very quiet environments below about 50 dB SPL. Exact values could not be read from the extracted text. — [VM3011 datasheet (SparkFun mirror)](https://cdn.sparkfun.com/assets/learn_tutorials/1/7/9/1/Vesper_Technologies_VM3011_Datasheet_5b5_5d-1893207.pdf); [Digi-Key article on always-on voice power](https://www.digikey.com/en/articles/how-to-reduce-power-consumption-in-always-on-voice-interface-designs)
- With Wi-Fi associated and auto light sleep, an ESP32-S3 averages 0.93–2.45 mA depending on DTIM. That is the floor a hardware wake-on-sound design could approach, plus the detector's own current. — [ESP-IDF Low Power Mode in Wi-Fi Scenarios](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-guides/low-power-mode/low-power-mode-wifi.html)

### Inferences
- **Software energy gate.** Compute RMS or peak on the 256 time-domain samples and run FFT plus classifier only above a noise floor. This saves at most the 0.2–1 mA computed in section 2. It is still a good structure for later: it is a prerequisite for any sleep-based design, and it reduces false triggers. Keep the gate threshold low and adaptive (noise-floor tracking) to avoid missing quiet events.
- **External analog path.** An analog mic, preamp, envelope detector and comparator feed a GPIO (EXT1) wake. The S3 sits in light sleep with Wi-Fi in DTIM-keeping auto light sleep (a few mA). On wake it enables I2S and classifies.
  - Missed onset = light-sleep wake + I2S/PLL start + INMP441 power-up/settling + at least one 16–32 ms frame. Short impulsive sounds (knock, bark, a call of the user's name) risk being cut or missed. Long or repetitive sounds (smoke-alarm T3 pattern, doorbell, phone ring) would usually still be caught.
  - It also requires `CONFIG_PM_ENABLE` and tickless idle, which are not in the Arduino precompiled libraries (section 1). That means moving to ESP-IDF or a rebuilt core, plus new hardware. This is a "version 2" architecture.
- **ULP-RISC-V sampling of an analog envelope.** Sampling a rectified, low-pass envelope at a few hundred Hz is plausible. Sampling raw audio at kHz rates from the ULP is not practical. The forum ADC issues mean it needs careful validation. It still needs the analog front end, so it offers little over a comparator GPIO wake.
- **Wake-on-sound mic (VM1010/VM3011 class).** This is the most elegant option, at about 10 µA for the detector, but it is a hardware redesign. Availability or longevity after Vesper's corporate changes was not verified.
- **Recommendation for "certainty on battery".** Keep continuous I2S. Get the hours from battery capacity and from the large non-CPU loads: backlight, Wi-Fi mode and TX power, motor.

### Gaps
- No published ESP32-S3 measurement of wake-from-light-sleep latency plus I2S restart time was found. It must be measured with a GPIO toggle and an oscilloscope.
- No ESP-Skainet "low-power wake word" current figures were found in this session. Espressif's AFE/WakeNet generally assumes continuous audio capture, but this was not confirmed.
- Not verified: current availability of the Vesper VM1010/VM3011 parts, or the INMP441 power-up/settling time.

---

## 4. Wi-Fi strategies: listen interval/DTIM, MAX_MODEM, TX power, disconnect-and-reconnect, ESP-NOW, BLE

### Takeaway
Because the CPU must stay awake for audio, Wi-Fi's marginal cost in STA modem sleep is only about 2 mA above the awake-CPU floor (Espressif: 40.1 mA at DTIM1 against a 37.8 mA floor). DTIM10 or MAX_MODEM shaves about 2 mA at most. Disconnecting Wi-Fi saves those about 2 mA but costs about 0.2–2 s of reconnect latency, and it breaks the bracelet-hosted WebSocket server. BLE does not save meaningful power when the CPU cannot light-sleep. The big Wi-Fi risks are elsewhere:
- SoftAP fallback, where the radio is effectively always on;
- disconnected or scanning states;
- TX peaks of about 340 mA at 21 dBm, which matter for brownout and argue for lowering TX power.

### Cited Findings
- At 160 MHz without DFS, ESP32-S3 STA modem-sleep average is 40.1 / 38.7 / 38.2 mA at DTIM 1/3/10, with a minimum of about 37.8–37.9 mA and maximum 235–267 mA. A large listen interval saves power but may miss DTIMs and broadcast data; the example uses `listen_interval = 3`. — [ESP-IDF Low Power Mode in Wi-Fi Scenarios, ESP32-S3](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-guides/low-power-mode/low-power-mode-wifi.html)
- ESP32-S3 RF peak currents (3.3 V, TX at 100% duty): TX 802.11b 1 Mbps at 21 dBm is 340 mA; 802.11g 54 Mbps at 19 dBm is 291 mA; 802.11n HT20 MCS7 at 18.5 dBm is 283 mA; RX 802.11b/g/n HT20 is 88 mA (HT40: 91 mA). BLE TX: 335 mA at 21 dBm, 193 mA at 9 dBm, 176 mA at 0 dBm; BLE RX: 93 mA. — [ESP32-S3 Datasheet v2.2, Tables 5-7/5-8](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf)
- Arduino 2.0.14 exposes `WiFi.setTxPower(wifi_power_t)` with steps from `WIFI_POWER_19_5dBm` down to `WIFI_POWER_MINUS_1dBm`, including 8.5, 7, 5 and 2 dBm. The precompiled max is `CONFIG_ESP_PHY_MAX_WIFI_TX_POWER=20`. — local `libraries/WiFi/src/WiFiGeneric.h` and `tools/sdk/esp32s3/sdkconfig`, arduino-esp32 2.0.14 (inspected in this session)
- Reconnect latency reports:
  - About 200 ms with a static IP versus up to about 2 s with DHCP, per an open issue. — [arduino-esp32 issue #11139](https://github.com/espressif/arduino-esp32/issues/11139)
  - About 0.2 s with a static IP plus a known BSSID, per an ESPHome user. — [Home Assistant community](https://community.home-assistant.io/t/how-to-quickly-detect-when-an-esphome-becomes-available/892796)
  - About 1.4 s (open network) or about 2.0 s (WPA2) with a fixed channel. — [esp32.com p=36731](https://esp32.com/viewtopic.php?p=36731)
  - In 2018, Espressif staff said setting BSSID does not accelerate ESP32 connection. — [esp32.com p=34571](https://esp32.com/viewtopic.php?p=34571)
  - On ESP8266, about 3.9 s median normally and about 1.1 s with BSSID and channel. — [softplus esp8266-wifi-timing](https://github.com/softplus/esp8266-wifi-timing) (ESP8266, not S3)

  Single-user reports with conflicting conclusions.
- BLE figures:
  - Espressif FAQ: 42.67 mA average when advertising at a 40 ms interval (generic, CPU not sleeping). — [ESP-FAQ BLE](https://docs.espressif.com/projects/esp-faq/en/latest/software-framework/bt/ble.html)
  - Espressif tech note for ESP32-S3 BLE: light sleep with main XTAL is 3.3 mA, light sleep with 32 kHz XTAL is 230 µA. — [ESP Techpedia BLE performance](https://docs.espressif.com/projects/esp-techpedia/en/latest/esp-friends/advanced-development/ble-application-note/performance.html)
  - Espressif staff on the S3 forum give a floor of about 240 µA between advertising events, which needs light sleep. — [esp32.com p=111706](https://esp32.com/viewtopic.php?p=111706)
  - A Seeed comparison concluded ESP32 parts are poor at low-current BLE advertising compared with nRF52840/MG24. — [Seeed forum BLE advertising comparison](https://forum.seeedstudio.com/t/ble-advertising-current-comparison-esp32c3-c6-s3-mg24-nrf52840/287847)
- Bluetooth keeps `ESP_PM_NO_LIGHT_SLEEP` even in modem sleep unless configured otherwise. — [ESP-IDF Power Management, ESP32-S3](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/power_management.html)
- Arduino 2.0.14 precompiled libraries use Bluedroid (`CONFIG_BT_BLUEDROID_ENABLED=y`, NimBLE not set). The core 3.x lib builder switches to NimBLE. — local sdkconfig; [lib-builder defconfig.common](https://github.com/espressif/esp32-arduino-lib-builder/blob/master/configs/defconfig.common)

### Inferences
- **DTIM / listen interval / MAX_MODEM.** Expected saving is about 1–2 mA (40.1 → 38.2 mA in Espressif's 160 MHz no-DFS data).
  - How to set it: call `WiFi.setSleep(WIFI_PS_MAX_MODEM)`, or `esp_wifi_set_ps()`, plus `wifi_config_t.sta.listen_interval` (e.g., 3–10, about 0.3–1 s at the usual 102.4 ms beacon) through `esp_wifi_get_config`/`esp_wifi_set_config` before connecting.
  - Cost: phone→bracelet traffic (WebSocket pings, app commands) is delayed by up to one listen interval. Bracelet→phone alerts are sent immediately, because the STA wakes to transmit.
  - Router DTIM is set on the router, often 1–3. MAX_MODEM only helps if `listen_interval > 1`.
- **TX power.** Lowering TX power to about 8.5–11 dBm with `WiFi.setTxPower(...)`, after `WiFi.begin()`/mode set, has a small effect on average current, since TX duty is low. Its real value is cutting peak current: the BLE table shows TX current roughly halving from 21 dBm to 0 dBm, and Wi-Fi likely behaves similarly. That reduces rail sag at the same moment the ERM motor starts. Check RSSI and link margin in the real house; adapt TX power to RSSI if needed.
- **Disconnect between alerts.** This saves only the about 2 mA modem-sleep overhead plus beacon RX. Reconnecting costs about 0.2–2 s at about 100–300 mA, plus a delayed alert. It also makes the bracelet's WebSocket server unreachable. Not recommended unless the architecture changes to "bracelet is client, pushes alerts".
  - If tried, use a static IP plus cached BSSID/channel to approach about 0.2 s, and measure the latency.
- **ESP-NOW.** Phones cannot receive ESP-NOW natively, so it needs an ESP relay at home, and receiving ESP-NOW requires the radio on. No benefit for this design.
- **BLE as Wi-Fi replacement.** Without light sleep (I2S blocks it), the chip floor stays about 22+ mA. BLE would replace roughly the 2 mA Wi-Fi overhead with a comparable or smaller one, plus a full app/protocol rewrite and Bluedroid RAM cost on 2.0.14. Running BLE and Wi-Fi together adds coexistence arbitration. Not justified for power alone.
- **SoftAP fallback.** An AP must beacon and listen continuously, so expect roughly RX-level current, about 88–91 mA RF plus CPU, not the modem-sleep 2 mA overhead. Give the AP fallback a timeout (e.g., 3–5 min, then retry STA or radio off) and show the AP state on the display. This must be measured.
- **Disconnected/searching STA.** Because `CONFIG_ESP_WIFI_STA_DISCONNECTED_PM_ENABLE` is off in 2.0.14, a reconnect loop may keep the radio awake. Use back-off reconnect intervals (e.g., 5 s → 30 s → 2 min) and measure the current in this state.

### Gaps
- No ESP32-S3 measurement of SoftAP-mode average current with one client was found.
- No measured S3 Wi-Fi TX current at reduced power levels (e.g., 8.5 dBm) was found. The halving estimate is extrapolated from the BLE table.
- No controlled ESP32-S3 benchmark of fast reconnect was found. Reports conflict.
- No source found on how often an idle WebSocket connection, with library-level pings, wakes the radio. It depends on the library.

---

## 5. Display: LCD sleep, backlight, redraw strategy

### Takeaway
After the always-on audio core, the backlight is probably the single biggest firmware-controllable load. Generic ST7789 modules draw about 20–40 mA of backlight. Turn the backlight fully off between alerts with LEDC duty 0, and put the controller in SLPIN (0x10) so it draws only µA. Wake the display only for alerts or a button or tap. Avoid full-frame pushes: one full 110 kB frame takes about 22 ms at 40 MHz SPI.

### Cited Findings
- ST7789 SLEEP IN (0x10) reduces controller consumption from about 6 mA to about 30 µA (another table on the same page says 5 µA). The display keeps its content in sleep but cannot be updated. Backlight consumption is about 20–40 mA, as a generic figure. — [done.land ST7789 page](https://done.land/components/humaninterface/display/tft/st7789/) (secondary source; datasheets at [Waveshare ST7789V3](https://files.waveshare.com/wiki/common/ST7789V3_V0.1.pdf), not read)
- Vincy's `tela.h` drives the backlight with LEDC at 5 kHz, 8-bit (`ledcSetup(CANAL_LUZ, 5000, 8)`). — repo file (inspected)
- The SPI master holds `ESP_PM_APB_FREQ_MAX` per transaction (relevant only if PM is ever enabled). — [ESP-IDF Power Management, ESP32-S3](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/power_management.html)

### Inferences
- **Scale of the saving.** If the backlight stays on continuously at even 20 mA, it roughly doubles average consumption, given about 25–40 mA for chip plus mic plus Wi-Fi. Turning it off except for about 5–10 s per alert reduces its contribution to about `I_BL × (alerts/h × on-time)/3600`, which is negligible.
- **Display sequence.**
  - Alert: SLPOUT (0x11), wait (the datasheet specifies a delay before further commands; commonly about 120 ms, not verified here), draw, fade the backlight in.
  - After the timeout: fade the backlight out, then SLPIN.
  - Also consider DISPOFF (0x28) before SLPIN to avoid visual artifacts.
- **Redraw cost.** A full frame is 172 × 320 × 2 B = 110,080 B, about 22 ms at 40 MHz or about 11 ms at 80 MHz SPI, with CPU and DMA active. At "rare" updates this is negligible energy-wise, but use partial windows (`setAddrWindow` over a changed region) for status icons. Do not redraw at a fixed rate when nothing changed.
- **PWM dimming.** Keep backlight dimming PWM (5 kHz is fine). A low brightness of about 20–30% for alerts cuts backlight current roughly proportionally, assuming the backlight is driven by a transistor or driver from the PWM pin.
- **Low battery.** On low battery, reduce the alert backlight level and duration.

### Gaps
- The actual backlight current of the Waveshare ESP32-S3-LCD-1.47 and the ST7789 sleep current from its own datasheet were not confirmed. Both must be measured: backlight off versus 25/50/100%.
- The exact SLPOUT→command delay was not verified in the datasheet during this session.

---

## 6. Brownout robustness and low-battery logic in firmware

### Takeaway
The S3's default brownout reset level is 7, an estimated 2.44 V on the 3.3 V rail. Arduino 2.0.14 uses it. The chip's recommended supply range is 3.0–3.6 V, and Espressif asks for at least 500 mA of supply capability. Reset risk peaks when Wi-Fi TX (about 300+ mA peaks) coincides with ERM start-up on a sagging Li-Po behind an LDO. Firmware mitigations:
- lower Wi-Fi TX power;
- soft-start the motor with a PWM ramp and stagger it away from TX;
- check battery voltage before starting Wi-Fi at boot, to avoid reboot loops;
- issue a low-battery warning, then shut down into deep sleep at a threshold above the Li-Po protection cutoff;
- log `esp_reset_reason()` to NVS so brownouts become visible in tests.

### Cited Findings
- ESP32-S3 brownout levels (Kconfig `ESP_BROWNOUT_DET_LVL_SEL`, default 7). The voltages are "estimates", with chip-to-chip variation. — [esp-idf v5.3 Kconfig.system (esp32s3)](https://github.com/espressif/esp-idf/blob/v5.3/components/esp_system/port/soc/esp32s3/Kconfig.system)

  | Level | 7 (default) | 6 | 5 | 4 | 3 | 2 | 1 |
  |---|---|---|---|---|---|---|---|
  | Estimated threshold | 2.44 V | 2.56 V | 2.67 V | 2.84 V | 2.98 V | 3.19 V | 3.30 V |

- Arduino-ESP32 2.0.14 S3 precompiled config: `CONFIG_ESP32S3_BROWNOUT_DET=y`, `CONFIG_ESP32S3_BROWNOUT_DET_LVL=7`. This cannot be changed without rebuilding the libraries. — local sdkconfig (inspected)
- ESP32-S3 recommended VDD3P3/VDDA/VDD3P3_RTC/VDD3P3_CPU: 3.0 V min, 3.3 V typ, 3.6 V max. Cumulative input current must be at least 0.5 A ("If you use a single power supply, the recommended output current is 500 mA or more"). — [ESP32-S3 Datasheet v2.2, Table 5-2](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf)
- Wi-Fi TX peak is 340 mA at 21 dBm (802.11b). Espressif modem-sleep measurements show maxima of 235–267 mA without DFS. — [Datasheet Table 5-7](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf); [ESP-IDF Low Power Wi-Fi](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-guides/low-power-mode/low-power-mode-wifi.html)
- Measurement setups can themselves cause brownouts. A large series resistance (meter shunt) "starves current from the unit during a momentary wake cycle, forcing the voltage to droop to brownout levels". — [Digi: Recommended sleep current measurements](https://www.digi.com/Support/knowledge-base/recommended-sleep-current-measurements)
- Deep sleep with only RTC memory powered is 7 µA at the chip. — [Datasheet Table 5-10](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf)

### Inferences
- **Threshold interpretation.** Level 7 (2.44 V) is well below the 3.0 V recommended minimum. The chip may misbehave (flash/PSRAM errors, RF failures) before a brownout reset triggers, so do not rely on the BOD as the low-battery protection. Do it in firmware with an ADC battery measurement.
  - Changing to a higher BOD level needs a rebuilt SDK, or ESP-IDF. A runtime register change is possible but undocumented for Arduino, and the voltages are estimates anyway.
- **TX power.** Use `WiFi.setTxPower(WIFI_POWER_11dBm)` or 8.5 dBm right after the Wi-Fi mode is started. This lowers TX peaks, possibly roughly halving them per the BLE scaling, at a small range cost. Verify RSSI at the farthest room.
- **ERM soft-start.** Ramp LEDC duty from 0 to the target over about 30–100 ms (e.g., 10 steps), instead of a step. Optionally do a short kick then hold, if the motor needs it to start. Avoid starting the motor and sending the WebSocket alert in the same few ms: send the alert first, then start the ramp about 20–50 ms later, or the reverse. Alert latency is unaffected to a human.
- **Boot sequence on low battery.**
  1. At boot, read battery voltage (ADC plus divider, with averaging) before `WiFi.begin()` and before the backlight comes on.
  2. If below `V_shutdown`, show a brief "battery empty" message with backlight at low PWM if possible, then `esp_deep_sleep_start()`. Use a long timer wake (e.g., hourly) or none, relying on the charger or reset button.
  3. Use hysteresis: require `V > V_shutdown + 0.1–0.15 V` to resume. This prevents reboot loops where Wi-Fi start-up current causes a brownout, reset, restart.
- **Thresholds.** Use rest-referenced thresholds measured under the device's real load. Typical starting points (assumptions to be tuned on the bench):
  - warning at about 3.55–3.6 V under load, with the app notified and an icon shown;
  - critical at about 3.45 V, with backlight and motor intensity limited;
  - shutdown at about 3.35–3.4 V under load, accounting for LDO dropout so the 3.3 V rail stays at or above 3.0 V.

  Below that, the LDO output falls under the chip's 3.0 V minimum.
- **Deep-sleep current.** The board's total current in deep sleep (LDO quiescent current, LCD controller, INMP441, battery divider) will be much higher than 7 µA and must be measured. Put the LCD in SLPIN, turn the backlight off and ideally power-gate the mic before deep sleep. Use a high-value divider, or switch it, so the cell is not drained over weeks.
- **Reset forensics.** Store `esp_reset_reason()` (look for `ESP_RST_BROWNOUT`), a boot counter and the last battery voltage in NVS or RTC memory, and report them to the app. This makes brownouts measurable during the autonomy test. This is an IDF API, not re-verified in this session.

### Gaps
- The actual LDO part and dropout on the Waveshare board, the battery protection IC cutoff voltage and the ERM start current were not researched here; they belong to the hardware notes. They set the real `V_shutdown`.
- No source quantified the S3's real brownout threshold distribution. Kconfig says the values are estimates.

---

## 7. Bench measurement methodology, test matrix and acceptance criteria

### Takeaway
Measure on the battery lead, not on USB. Use an instrument with low burden and fast sampling: a Nordic PPK2 in ampere-meter mode, or a low-value shunt plus INA226 logger, with an oscilloscope on the shunt for peaks. A multimeter in series is fine for steady-state checks only. Its burden voltage (about 1–2 mV/mA on mA ranges) can sag the rail by hundreds of mV at Wi-Fi/motor peaks and cause the brownouts you are trying to test. Then confirm the computed autonomy with at least one full-discharge run of a defined usage profile, logging battery voltage, alerts and reset reasons.

### Cited Findings
- Nordic PPK2:
  - measures 200 nA to 1 A, with resolution between 100 nA and 1 mA depending on range;
  - samples at 100 ksps;
  - in source-meter mode outputs 0.8–5.0 V, up to 1 A with two USB cables;
  - in ampere-meter mode the DUT supply must be 0.8–5 V.

  — [Nordic PPK2 product page](https://www.nordicsemi.com/Products/Development-hardware/Power-Profiler-Kit-2); [Nordic PPK2 user guide (Mouser PDF)](https://mouser.com/pdfDocs/Nordic_PPK2_UG.pdf); [element14 PPK2 page](https://community.element14.com/products/devtools/product-pages/w/documents/71882/nordic-power-profiler-kit-ii)
- TI INA226:
  - 16-bit ADC with a 2.5 µV shunt LSB and a 1.25 mV bus LSB;
  - bus 0–36 V;
  - conversion time from 140 µs (CT=000) up to 8.244 ms, with configurable averaging; one example is 588 µs × 4 averages, about 4.7 ms;
  - alert pin for over/under-voltage, power and conversion ready.

  — [TI INA226 datasheet](https://www.ti.com/lit/gpn/INA226)
- Burden voltage:
  - Meters specify burden in mV/mA; a "low" figure is about 1 mV/mA, and a Fluke 87 is about 1.8 mV/mA on the mA range.
  - Lowering the range does not necessarily reduce burden.
  - Range switching can disconnect the circuit and reset it.

  — [Stuart's Projects: Measuring low currents](https://stuartsprojects.github.io/2018/09/09/measuring-low-currents.html); [EEVblog uCurrent article (PDF)](https://www.mikrocontroller.net/attachment/668742/uCurrentArticle.pdf); [EEVblog uCurrent](https://www.eevblog.com/projects/ucurrent/)
- Series resistance in the measurement path can droop the supply to brownout during wake bursts. — [Digi knowledge base](https://www.digi.com/Support/knowledge-base/recommended-sleep-current-measurements)
- Espressif's reference current numbers were taken in a shielded box. Average, maximum and minimum are all reported, with maxima of about 113–267 mA in modem sleep. — [ESP-IDF Low Power Wi-Fi](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-guides/low-power-mode/low-power-mode-wifi.html)

### Inferences (proposed methodology)

**A. Instruments, from best to adequate**
1. **PPK2 in ampere-meter mode, in series with the real Li-Po.** This captures 100 ksps averages, Wi-Fi beacon/TX bursts and motor start, including the cell's real internal resistance. The 1 A limit is enough for the S3 (TX ≤ 340 mA) plus ERM plus backlight, but check that the motor stall current does not push the total above 1 A. Export CSV and compute the mean over at least 5–10 min windows per scenario. Optionally use source-meter mode to emulate a battery at fixed voltages (e.g., 4.1, 3.7, 3.5, 3.4 V) for brownout margin tests.
2. **Shunt plus INA226 logger (about US$5).**
   - Use a 50–100 mΩ shunt in the battery lead. With 0.1 Ω, 1 LSB is 25 µA and full scale (±81.92 mV) is about 819 mA, so use 0.05 Ω if motor plus TX peaks can exceed that.
   - Read it with a second microcontroller (another ESP32 or an Arduino) that logs to SD or serial. Do not use the DUT itself, so that the logging load and resets do not corrupt the data.
   - Use shunt-only continuous mode with averaging (e.g., 1.1 ms × 16) so the logged values approximate a true mean.
   - The INA226 also logs bus voltage, which gives the discharge curve for free.
   - The INA219 is a common cheaper alternative with coarser resolution; specs not researched here.
3. **Same shunt plus oscilloscope.** Look at peaks and rail sag: probe the 3.3 V rail and the battery terminal at the same time. Trigger on Wi-Fi TX bursts and motor start, and record the minimum of the 3.3 V rail. Several scopes' "mean" measurement over long time bases gives a usable average.
4. **Multimeter in series.** Only for steady states (backlight on/off, AP mode). Use the 10 A/A range to reduce burden at these currents, and never switch ranges with the device running. Do not use it to judge brownout behaviour.
5. **USB power meter (5 V).** It measures charger, LDO and charging current, not battery operation. Use it only for quick A/B comparisons on USB power with the battery disconnected, and never as autonomy evidence.

**B. Test matrix** (measure the mean current for each row, at least 10 min, at 3.8 V and 3.5 V)

| # | Scenario | Notes |
|---|---|---|
| 1 | STA connected, app connected via WebSocket, display off, no sounds | Baseline "listening" |
| 2 | Same as 1, with the router DTIM noted; `WIFI_PS_MIN_MODEM` vs `MAX_MODEM` + listen_interval 3/10 | Expect about 1–2 mA delta |
| 3 | Same as 1, TX power default (20 dBm) vs 11 vs 8.5 dBm | Average plus peak |
| 4 | Display on: backlight 25 / 50 / 100% | Quantifies the biggest firmware lever |
| 5 | Alert cycle: sound → classify → WebSocket alert → motor pattern → display for N s | Energy per alert (mA·s); measure peak current and rail minimum |
| 6 | Alerts per hour: 0, 6, 30, 60 (looped test sound) | Average = baseline + alerts/h × energy per alert |
| 7 | STA disconnected (router off) / reconnect loop | Possibly a high-current state |
| 8 | SoftAP fallback, with 0 and 1 phone connected | Expected much higher; justifies a timeout |
| 9 | CPU 80 vs 160 MHz (sanity check of the datasheet delta); busy-loop vs blocking build | Checks the idle (WAITI) behaviour |
| 10 | Low-battery stress: source meter or lab supply at 3.6 / 3.5 / 3.4 / 3.3 V, optionally 0.1–0.2 Ω in series to mimic an aged cell; 100 alerts with motor plus TX | Count resets |
| 11 | Deep-sleep / shutdown state current (board level) | Determines how long a "dead" bracelet can sit without over-discharging |

**C. Autonomy estimate and full-discharge test**
- **Estimate.** Compute `T_est = C_rated × 0.8 / I_avg(profile)`, where 0.8 is a derating for capacity tolerance, temperature, aging and the shutdown cutoff above 3.0 V.
  - Example (illustrative only): 500 mAh with 35 mA average gives about 11.4 h.
  - `I_avg(profile) = I_baseline + (alerts/h × Q_alert)/3600 + display/backlight duty share`.
- **Full-discharge procedure.**
  1. Charge to full (charger termination) and rest 30–60 min.
  2. Disconnect USB.
  3. Run the "typical day" profile, e.g., STA connected, app connected, 10 alerts per hour played from a speaker on a timer, display only on alerts.
  4. Log battery voltage and current (INA226/PPK2) every ≤1 s. Have the firmware also log its own battery ADC reading, reset reason and alert count to the app or NVS.
  5. Stop at the firmware shutdown.
  6. Record total hours, time from low-battery warning to shutdown, minimum rail voltage seen and any unexpected resets.
  7. Repeat at least twice. If the bracelet will be worn outdoors or in a cold room, run once at the lower temperature.
- **Cross-check.** Integrate the measured current over the run (mAh delivered) against the battery rating. A large gap means either measurement error or a battery below its nominal capacity.

**D. Proposed acceptance criteria** (to be set by the team; values are suggestions)
1. Measured autonomy in the "typical day" profile ≥ target × 1.2 (e.g., at least 1.2 × 12 h for a full waking day plus margin) in every full-discharge run.
2. Zero unexpected resets (`ESP_RST_BROWNOUT`, panic, watchdog) during full-discharge runs, and zero resets in 100 combined motor+TX alerts at the critical-battery voltage on the bench (test 10).
3. The 3.3 V rail never goes below 3.0 V (datasheet minimum) during alert bursts at or above `V_shutdown`, as seen on the scope.
4. The low-battery warning reaches the app and display at least 30–60 min before shutdown under the typical profile. Shutdown happens at the configured voltage without reboot loops, and board deep-sleep current is low enough not to over-discharge the cell over at least 2 weeks.
5. Detection is not degraded on battery: the same reference sound set (alarm, doorbell, name call, knock) played at fixed SPL gives the same detection rate at 4.1 V, 3.7 V and 3.5 V, and while Wi-Fi is reconnecting.
6. Worst-case non-typical modes are documented: AP fallback, disconnected STA, backlight at 100%. The AP fallback must time out.

### Gaps
- No public, controlled measurement of a comparable ESP32-S3 continuous-audio + Wi-Fi wearable was found. The baseline estimates here (about 25–40 mA plus board loads) are inference from datasheet tables and Espressif's Wi-Fi measurements, and must be replaced by bench data.
- INA219 specifications and DMM averaging behaviour for pulsed loads were not researched in this session.
- PPK2 accuracy specification (%) was not retrieved; the Nordic product page blocked automated fetch (HTTP 403).
