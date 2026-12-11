# Vincy bracelet: peripheral power draw, Li-Po battery choice and safety

Scope: current of the peripherals around the ESP32-S3 (LCD and backlight, AXS5106L touch, INMP441 microphone, 1027 coin ERM motor with BC337 driver), Li-Po cell options and their protection, wearable/Li-Po safety, and haptic-perception notes that affect energy. ESP32-S3 core and Wi-Fi currents are out of scope (covered elsewhere).

Conventions: "est." means an engineering estimate derived here, not a sourced number. On this board the 3.3 V rail comes from a linear LDO. For a linear LDO, battery current is about equal to the 3.3 V load current (inference, see Section 1). So mA figures on the 3.3 V rail can be added directly to the battery-side budget.

---

## 1. LCD module (JD9853 / ST7789 class, 1.47" 172x320 IPS) and LED backlight: full brightness, 10 % PWM, panel sleep

### Takeaway
No Waveshare document gives the backlight current for the ESP32-S3-Touch-LCD-1.47. The closest sourced figure is Waveshare's stand-alone 1.47" LCD module (same size, ST7789V3), whose wiki gives "3.3V 47mA" maximum for the whole module, backlight included. That figure and the board's 10 Ω series resistor point to roughly 20–40 mA of backlight current at 100 % (est.) and about 2–4 mA at 10 % PWM (est.). With the backlight off and the controller in Sleep In (0x10), the panel should drop from a few mA to tens of µA (ST7789-class figures; the JD9853 sleep current is "TBD" in its preliminary datasheet).

### Cited Findings
- The ESP32-S3-Touch-LCD-1.47 wiki gives display controller JD9853, touch controller AXS5106L, resolution 172 × 320, and "Measured around 530 cd/m²" maximum brightness. It gives no backlight current, LDO or charger figures, and no sleep-current figures. Its only power statement is "multiple power modes to realize low power consumption" — [Waveshare wiki ESP32-S3-Touch-LCD-1.47](https://www.waveshare.com/wiki/ESP32-S3-Touch-LCD-1.47)
- The Waveshare 1.47inch LCD Module (stand-alone, ST7789V3 controller, 3.3 V/5 V) FAQ gives maximum power consumption "3.3V 47mA" for the whole module, logic and backlight together. The page gives no separate backlight current — [Waveshare wiki 1.47inch LCD Module](https://www.waveshare.com/wiki/1.47inch_LCD_Module)
- DFRobot's 1.47" 172×320 IPS module (ST7789V3) lists the backlight as "3 White LED Parallel" and brightness 600 cd/m² typ. It gives no current — [DFRobot DFR0995 wiki](https://wiki.dfrobot.com/dfr0995/)
- Adafruit's 1.47" 320×172 ST7789 guide gives no backlight current. It says the BL pin is pulled high by default and "you can PWM at any frequency or pull down to turn the backlight off" — [Adafruit learn guide](https://learn.adafruit.com/adafruit-1-47-round-rectangle-tft-display?view=all)
- JD9853 datasheet (Preliminary V0.00, 25 Apr 2023):
  - In Sleep In mode "the DC:DC converter, Internal oscillator and panel driver circuit are stopped. Only the MCU interface and memory works with IOVCC power supply. Contents of the memory are safe."
  - After SLPIN (10h) the display blanks automatically, and the host must "wait 5msec before sending next command". The host must wait 120 ms after a Sleep Out command before sending Sleep In.
  - The DC-characteristics row "Current consumption Sleep In mode" (VCI = 2.8 V, IOVCC = 1.8 V) is listed as **TBD**, so the JD9853 has no published sleep-current figure.
  - Source: [JD9853 datasheet (Waveshare-hosted)](https://files.waveshare.com/wiki/common/Jd9853_datasheet.pdf)
- An ST7789-class panel module datasheet (DM-TFT13-377) lists Sleep_In VDD current 15 µA typ / 30 µA max, and about 5–10 µA on VDDIO — [DM-TFT13-377 panel datasheet](https://cdn.shopify.com/s/files/1/0264/7629/files/DM-TFT13-377panel_Datasheet.pdf) (figures from search excerpt)
- A third-party ST7789 page says sleep mode drops controller current "from 6mA to 30μA". It warns that a display left awake while the MCU is in deep sleep keeps drawing several mA — [done.land ST7789](https://done.land/components/humaninterface/display/tft/st7789/) (secondary source)
- Backlight drive on this board (from the assignment, not independently verified): an NPN 8050 transistor with a 10 Ω resistor, PWM from GPIO46. The panel datasheets (Waveshare "1.47inch_LCD_Datasheet.pdf" and "SPEC_LBS147TC-IG01") are image/CID-font PDFs, and their backlight Vf/If tables could not be extracted — [Waveshare 1.47inch LCD Module wiki (datasheet links)](https://www.waveshare.com/wiki/1.47inch_LCD_Module)

### Inferences
- **Full-brightness backlight current (est.)**:
  - If the 10 Ω resistor is in series with the LED string fed from 3.3 V: I_BL ≈ (3.3 V − V_f − V_CE(sat)) / 10 Ω.
  - With a white-LED V_f of about 2.8–3.0 V and V_CE(sat) of about 0.1 V, this gives about 20–40 mA. It is consistent with the 47 mA maximum for the whole Waveshare 1.47" module.
  - Use **~30 mA (range 20–40 mA)** for budgeting, and measure it. The current is very sensitive to V_f because only about 0.2–0.5 V is left across the resistor.
- **10 % PWM (est.)**: with the transistor switched hard, average LED current scales about linearly with duty, so about 2–4 mA. LED efficacy is not linear, so perceived brightness will not be exactly 10 %.
- **Display logic, sleep out (est.)**: a few mA. The done.land figure is 6 mA for ST7789. The Waveshare 47 mA module maximum minus about 30–40 mA of backlight leaves roughly 5–15 mA for logic. Treat **~5 mA** as a working estimate until measured.
- **Savings per idle hour (est.)**:
  - Backlight 10 % → off: about 2–4 mAh/h.
  - Panel Sleep In (0x10) instead of sleep out: about 5 mAh/h. Sleep In drops logic from about 5 mA to about 0.03 mA, using ST7789-class numbers.
  - Combined, about **7–9 mAh/h**, roughly 170–215 mAh/day. That is comparable to the whole capacity of a 200–250 mAh cell. Turning the screen off between alerts is therefore the single largest peripheral saving.
- **Wake latency (est.)**: a Sleep Out plus a redraw takes on the order of 5–120 ms (JD9853 timing rules). This is negligible for an alert that already keeps the screen on for 8 s.
- **Alert backlight cost (est.)**: 8 s at 100 % instead of 10 % adds about 27–36 mA × 8 s ≈ 0.06–0.08 mAh per alert.
- **Linear LDO**: with a linear LDO, battery current ≈ load current plus the LDO quiescent current. Energy drawn from the cell is therefore I × V_BAT, not I × 3.3 V.

### Gaps
- No primary-source backlight V_f/I_f for the panel used on the ESP32-S3-Touch-LCD-1.47. The panel datasheets are not text-extractable, and the board wiki gives no figure. Measuring the current with a meter in series with the battery, backlight 0 %/10 %/100 %, is the only reliable route.
- JD9853 sleep current is "TBD" in the only available datasheet (preliminary V0.00).
- Whether the 10 Ω resistor is in the LED path or the base path was not verified against the schematic (ESP32-S3-Touch-LCD-1.47-Schematic.pdf, linked from the wiki).

---

## 2. AXS5106L touch controller (unused but powered)

### Takeaway
The only datasheet found is for the AXS5106**S** (Waveshare-hosted). It lists normal ≥1.2 mA, idle ≥100 µA, LPWG ≥10 µA and sleep ≥5 µA. The chip drops from normal to idle by itself when not touched and is woken from sleep over I²C. An unused but powered controller therefore probably sits at about 0.1 mA (idle). Commanding it to sleep would save about 0.1 mA, which is small compared with the display and microphone.

### Cited Findings
- AXS5106S is a self-capacitance touch controller "very suitable for ... smart watches and smart bracelets". It supports four work modes: Normal, Idle, LPWG (low-power wake-up gesture) and Sleep — [AXS5106 datasheet V1.0 (Waveshare-hosted)](https://files.waveshare.com/wiki/common/AXS5106_DataSheet_EN.pdf)
- Mode currents: "sleep mode power consumption is as low as 5uA, the LPWG mode consumption is as low as 10uA, the Idle mode consumption is as low as 100uA, and the normal mode power consumption is as low as 1.2mA". Supply is 2.7 V to 3.6 V, QFN20 3×3 mm — [AXS5106 datasheet](https://files.waveshare.com/wiki/common/AXS5106_DataSheet_EN.pdf)
- "When there is no touch for a configurable interval, MCU automatically switch into idle mode." In sleep mode the "MCU enters ultra low-power mode and can be wakeup by IIC". Pins include RESX and INT — [AXS5106 datasheet](https://files.waveshare.com/wiki/common/AXS5106_DataSheet_EN.pdf)
- Zephyr describes the AXS5106L as a self-capacitive touch controller on I²C. The binding page gives no power data — [Zephyr chipsourcetek,axs5106l binding](https://docs.zephyrproject.org/latest/build/dts/api/bindings/input/chipsourcetek,axs5106l.html)

### Inferences
- Untouched, the controller should sit in idle at **~0.1 mA (est.)**, about 2.4 mAh/day. Sending it to sleep (≥5 µA) saves about 0.1 mA. The datasheet's "as low as" wording means these are best-case values.
- Holding RESX low indefinitely might also cut consumption, but this is not documented (see Gaps).

### Gaps
- No AXS5106L-specific datasheet was found. The L-vs-S difference is unknown.
- The I²C register or command that enters sleep is not in the datasheet text. It would have to come from the vendor (ChipSourceTek) driver code, for example the Waveshare demo or Zephyr driver.
- The current with RESX held low is not documented.

---

## 3. Microphone: INMP441 vs ICS-43434

### Takeaway
The INMP441 datasheet gives 1.4 mA typ / 1.6 mA max in normal mode in one supply row (1.8 V) and **2.2 mA typ / 2.5 mA max** in the other (3.3 V). At the board's 3.3 V the budget figure is therefore about 2.2–2.5 mA, not 1.4 mA. The ICS-43434 draws 490 µA (high-performance mode) or 230 µA (low-power mode), saving about 1.7–2 mA. It is marked EOL or last-time-buy by some sources.

### Cited Findings
- INMP441 datasheet (DS-INMP441-00 Rev 1.1), power-supply table:
  - First row: Normal mode 1.4 mA typ / 1.6 mA max; standby 0.8 mA; power-down 2 µA.
  - Second row: Normal mode **2.2 mA typ / 2.5 mA max**; standby 0.8 mA; power-down 4.5 µA.
  - The supply-voltage labels for the two rows did not survive text extraction. The ADMP441 (identical predecessor) assigns the 1.4/1.6 mA row to VDD = 1.8 V, so the second row corresponds to 3.3 V.
  - Source: [INMP441 datasheet (CERN copy)](https://microcontroller-course.web.cern.ch/Project_Material/resources/INMP441.pdf); [ADMP441 datasheet (Analog Devices)](https://www.analog.com/media/en/technical-documentation/obsolete-data-sheets/ADMP441.pdf)
- INMP441 modes:
  - Standby is entered when SCK stops; power-down is entered via CHIPEN low.
  - Output is zero for the first 2^18 SCK cycles after power-up, about 85 ms at 3.072 MHz (cycle count from datasheet; time computed).
  - The datasheet warns not to drive the clock while VDD is off, because the ESD diodes conduct.
  - Supply range 1.8 V to 3.3 V; SNR 61 dBA (datasheet headline); AOP 120 dB SPL; sensitivity −26 dBFS.
  - Source: [INMP441 datasheet](https://microcontroller-course.web.cern.ch/Project_Material/resources/INMP441.pdf)
- DigiKey lists INMP441ACEZ-R7 "Current - Supply 1.6 mA", and some listings mark the part obsolete — [DigiKey INMP441ACEZ-R7](https://www.digikey.com/en/products/detail/tdk-invensense/INMP441ACEZ-R7/2606606)
- ICS-43434 datasheet (DS-000069 v1.2):
  - High-performance mode **490 µA**, low-power mode **230 µA**.
  - Both modes: 64 dBA SNR, 120 dB SPL AOP.
  - Sample rates: 23–51.6 kHz in HP mode, 6.25–18.75 kHz in LP mode.
  - Source: [ICS-43434 datasheet v1.2 (SparkFun-hosted)](https://cdn.sparkfun.com/assets/a/9/c/9/1/DS-000069-ICS-43434-v1.2.pdf)
- Distributors list ICS-43434 supply current as 550 µA and the range as 1.65–3.63 V. Lifecycle status is inconsistent (EOL or last-time-buy on some TDK/DigiKey pages) — [DigiKey ICS-43434](https://www.digikey.com/en/products/detail/tdk-invensense/ICS-43434/6140298); [TDK ICS-43434 page](https://invensense.tdk.com/products/ics-43434/)

### Inferences
- **Budget**: about 2.2 mA (2.5 mA worst case) for the INMP441 at 3.3 V, continuously, since the bracelet always listens. That is about 53–60 mAh/day.
- **ICS-43434 saving**: switching to the ICS-43434 saves about 1.7–2.0 mA, roughly 40–48 mAh/day. LP mode (≤18.75 kHz sample rate, 230 µA) could fit if the classifier works at 16 kHz.
- **Standby is not useful**: standby (0.8 mA) saves little and is not useful for continuous listening.

### Gaps
- The exact VDD labels of the two INMP441 rows were reconstructed from the ADMP441, not read directly.
- No measured current for the common INMP441 breakout boards was found. They add an LDO or pull-ups on some versions.

---

## 4. 1027 coin ERM motor, BC337 driver, PWM at 72 % from VBAT, and energy per alert

### Takeaway
A 10 mm × 2.7 mm coin ERM rated at 3 V typically draws about 58–80 mA running, up to 90 mA rated maximum. Start current is about 100–150 mA, and the maximum operating voltage is 3.6 V (PMD 310-103).

At 72 % duty from V_BAT, the average motor voltage is about 2.95 V at 4.2 V, about 2.6 V at 3.7 V and about 2.4 V at 3.4 V. Vibration therefore weakens noticeably as the cell discharges. Energy per alert is small: about 0.03–0.05 mAh for the motor plus about 0.07 mAh for the 8 s backlight boost (est.).

### Cited Findings
- **Precision Microdrives 310-103** (10 mm × 2.7 mm coin, "Pico Vibe"):
  - Rated operating voltage 3 V; max operating voltage 3.6 V.
  - Typical rated operating current 58 mA; max rated operating current 90 mA.
  - Typical start current 106 mA; max start current 150 mA (at rated voltage).
  - Typical start voltage 1.2 V; max start voltage 2.3 V (with inertial test load).
  - Typical rated-load power 174 mW; typical amplitude 1.3 G (min 0.75 G, 100 g test sled); typical vibration efficiency 7.7 G/W.
  - Speed 12,200 ± 3,000 rpm.
  - Typical terminal resistance 61 Ω; typical terminal inductance 349 µH.
  - Typical lag time 40 ms, rise time 87 ms, stop time 115 ms; active brake time 45 ms.
  - MTTF 132.9 h (longevity test: 2 s on / 2 s off at 3.0 V, 32 °C, 48 motors, 720 h).
  - Operating temperature −20 to 70 °C; weight 1 g; 32 AWG leads.
  - Source: [PMD 310-103 datasheet](https://precisionmicrodrives.com/cdn/catalog_product/89437681-576e-46e1-97cf-5ae185adeb1c/310-103-datasheet.pdf)
- **PMD 310-101** (10 mm × 3.4 mm, 1.2 g): nominal 3 V, with a 2.3 V start voltage "that one must observe to ensure that the motor will start in every orientation". Typical output was raised to 1.2 G — [PR.com press release](https://www.pr.com/press-release/315773)
- **Generic "1027" (C1027BTF03)**: rated current ≤80 mA, starting current ≤100 mA, rated speed ≥9,000 rpm. Figures are from a search excerpt; the PDF text was not extractable — [C1027BTF03 specification](https://datasheet.sic-components.com/C1027BTF03-Specification.pdf%3Frnd%3D437)
- **Other 10 × 2.7 mm coin motors**: another 10 × 2.7 mm coin datasheet lists rated current ≤75 mA and start current ≤120 mA. Another 80 mA-rated sheet gives start current ≤120 mA. Both figures are from search excerpts, and the URL attribution is uncertain — [Mouser-hosted coin motor datasheet](https://www.mouser.com/datasheet/2/737/P1012_datasheet-1878792.pdf)
- **Retail 1027 motor**: 3 V, 10 × 2.7 mm, typical 80 mA at 3 V — [ProtoSupplies 1027 motor](https://protosupplies.com/product/3v-dc-1027-flat-vibration-motor/)
- **BC337**:
  - V_CE(sat) ≤ 0.7 V at I_C = 500 mA, I_B = 50 mA.
  - h_FE at I_C = 100 mA, V_CE = 1 V: 100–630 for the base part (BC337-16: 100–250; -25: 160–400; -40: 250–630). h_FE ≥ 60 at 300 mA.
  - Source: [BC337/BC338 datasheet (DigiKey-hosted)](https://mm.digikey.com/Volume0/opasdata/d220001/medias/docus/6168/BC337_BC338.pdf); [Farnell BC337 datasheet](https://www.farnell.com/datasheets/1789499.pdf)

### Inferences
- **Base drive (est.)**: I_B ≈ (3.3 − ~0.75 V) / 470 Ω ≈ 5.4 mA. At I_C ≈ 100 mA this is a forced β of about 18, well below h_FE min (100), so the BC337 is in hard saturation.
  - V_CE(sat) at about 100 mA is expected near **0.1–0.2 V** (est.; the datasheet only specifies ≤0.7 V at 500 mA/50 mA).
  - Transistor dissipation is ≲20 mW while on, which is negligible.
  - Even the "-16" gain group saturates at this base current.
- **Effective motor voltage with 72 % duty (est.)**: V_avg ≈ 0.72 × (V_BAT − V_CE(sat)).
  - 4.2 V → ~2.95 V (≈ rated 3 V)
  - 3.7 V → ~2.6 V
  - 3.4 V → ~2.4 V
  - Near the 2.3 V maximum start voltage (310-103/310-101), some units may not start reliably in every orientation late in discharge.
  - Recommendation: compensate the duty from the measured V_BAT, duty = min(1, 3.0 V / (V_BAT − 0.15 V)). This holds about 3 V average and constant vibration strength.
  - Optionally use a 100 % "kick" for the first ~30–50 ms to shorten the 40 ms lag plus 87 ms rise time. This stays within the PMD 3.6 V max only as a short transient (judgement, not sourced).
- **Instantaneous voltage at 4.2 V (est.)**: during each 20 kHz on-pulse the motor sees about 4.1 V, above the 3.6 V maximum.
  - Average voltage, which sets speed, stays at about 3 V.
  - The electrical time constant L/R ≈ 349 µH / 61 Ω ≈ 5.7 µs is short compared with the 36 µs on-time, so current is chopped rather than smoothed. RMS current is somewhat higher than average.
  - Start current at a 4.2 V pulse could reach about (4.2/3) × 106–150 mA ≈ 150–210 mA peak.
- **Datasheet inconsistency (est.)**: the 310-103 terminal resistance (61 Ω) is inconsistent with its 106 mA typical start current at 3 V (3 V/61 Ω ≈ 49 mA). Treat the 61 Ω as suspect and measure the actual motor.
- **Flyback diode**: a diode across the motor (or a Schottky to V_BAT) is needed with PWM of an inductive load. This is standard practice; no specific source was gathered.
- **Average battery current while vibrating (est.)**: about **50–90 mA**. At about 3 V average and rated load the motor uses 174 mW, i.e. about 47 mA from a 3.7 V cell plus PWM ripple losses. Generic 1027 motors are rated ≤80 mA.
- **Energy per alert (est.)**:
  - Motor, 0.75–2.7 s at 50–90 mA: ≈ 0.01–0.07 mAh (typ. ~0.04 mAh for a 2 s pattern at 70 mA).
  - Backlight boost, 8 s at +27–36 mA: ≈ 0.06–0.08 mAh.
  - Total ≈ **0.1–0.15 mAh per alert**.
  - At 10 alerts/h this is about 1–1.5 mAh/h, roughly 16–24 mAh over a 16 h waking day. This is small next to continuous listening (ESP32-S3 + microphone).
- **Motor life (est.)**: about 2 s × ~160 alerts/day ≈ 320 s/day ≈ 0.09 h/day of motor-on time. Against the PMD 132.9 h MTTF (3 V, 50 % duty test) that is years of use, as long as the average voltage stays at or below about 3 V.

### Gaps
- The exact datasheet of the specific "1027" motor bought (Jinlong/Vybronics/no-name) is unknown. Generic listings vary: 75–80 mA rated, 100–120 mA start.
- No primary BC337 V_CE(sat)-vs-I_C curve value at 100 mA/5 mA was extracted; 0.1–0.2 V is an estimate.
- No PMD application-note citation was gathered for overdrive/kick or for the flyback diode.

---

## 5. Li-Po cell options for a wrist wearable, protection (PCM), usable capacity, board charger interaction, and availability in Brazil

### Takeaway
Realistic wrist-sized cells are:

| Format | Capacity | Size | Weight |
|---|---|---|---|
| 402030 | ~200 mAh | ~30 × 20 × 4 mm | ~4–5 g |
| 502030 | ~250 mAh | ≤31 × 20.5 × 5.3 mm | ~5 g |
| 503035 | ~500 mAh | ~29–36 × 4.75 mm | ~10.5 g |

Use a cell **with PCM**. Typical PCMs differ:
- DW01-type: over-discharge 2.4 V, over-charge 4.3 V, over-current at 150 mV across the FETs.
- EEMB LP502030-PCM: over-discharge 3.0 V, over-charge 4.28 V, **0.3 A continuous / 0.8 A for 3 s** limit.

The biggest safety risk is the board's charger. Sibling Waveshare 1.47" boards set the ETA6098 to 0.5–2 A. A 200–250 mAh cell is rated for at most 1C, i.e. 200–250 mA. Verify the ISET resistor before connecting a small cell, or use a ≥500 mAh cell.

### Cited Findings
- **EEMB LP502030-PCM-LD** (spec ZJQM-RD-SPC-A03249, 2017-12-15):
  - Capacity: nominal 250 mAh, minimum 230 mAh (0.2C); nominal 3.7 V; weight about 5 g.
  - Dimensions: T ≤ 5.3 mm, W ≤ 20.5 mm, L ≤ 31 mm (pack H ≤ 32 mm).
  - Charge: max 250 mA (1C), CC/CV 4.200 ± 0.020 V, end current 5 mA.
  - Discharge: max 500 mA (2C), cut-off 2.75 V.
  - Temperature: charge 0–45 °C; discharge −20 to +60 °C.
  - Cycle life 400 cycles at 0.5C, ending when a discharge lasts <96 min (≈80 % capacity).
  - Shipping state: 3.83–3.9 V with internal resistance ≤300 mΩ (pack); for air shipment 3.72–3.78 V.
  - Safety tests: 3C/4.8 V overcharge with no fire; short circuit with max temperature 150 °C; 130 °C oven for 30 min; −40/+75 °C cycling; 1 m drop; 11.6 kPa low pressure.
  - Source: [EEMB LP502030-PCM-LD specification](https://macrogroup.ru/upload/iblock/e3d/mn6d0finupmn2dsbdzdql60028vz1xp7/LP502030.pdf); [EEMB product page](https://www.eemb.com/product-130)
- **EEMB LP502030 PCM spec**:
  - Over-charge detection 4.28 ± 0.05 V (delay 0.96–1.40 s); release 4.175 ± 0.025 V.
  - Over-discharge detection **3.0 ± 0.10 V** (delay 115–173 ms); release 3.5 ± 0.05 V.
  - Max peak current 0.8 A for 3 s; **max constant loading current 0.3 A**; external short-circuit protection.
  - Source: [EEMB LP502030-PCM-LD specification](https://macrogroup.ru/upload/iblock/e3d/mn6d0finupmn2dsbdzdql60028vz1xp7/LP502030.pdf)
- **Adafruit 1578** (500 mAh):
  - 29 × 36 × 4.75 mm, 10.5 g, about 1.9 Wh, JST-PH lead.
  - Protection against overcharge, over-discharge and output short; "the battery will cut out when completely dead at 3.0V".
  - Charge at 500 mA or less.
  - "Like most lipos, the batteries we sell do not have thermistors built-in."
  - Warnings: don't short, bend, crush or puncture; don't charge or operate unattended; polarity differs between brands and reverse polarity can destroy the battery.
  - Source: [Adafruit product 1578](https://www.adafruit.com/product/1578)
- **402030 200 mAh listings**:
  - Most give about 30 × 20 × 4 mm.
  - Listed weights vary from 4 g to "approximately 10 g".
  - Some state a built-in protection chip or PCM.
  - One warns that below 2.7 V the battery can be irreversibly destroyed.
  - Cycle-life claims range from 500 to 2000.
  - A "200 mAh" from Abra is a different format (42 × 15 × 3.5 mm, 4.2 g).
  - Sources: [Zaitronics 402030](https://zaitronics.com.au/products/3-7v-200mah-lipo-battery-lithium-polymer-402030); [Besomi 402030](https://besomi.com/product/402030-besomi-200mah-3-7v-lithium-battery); [Ampul 402030](https://www.ampul.eu/en/battery/5084-li-pol-battery-200mah-37v-402030-3-wires); [Abra 200 mAh](https://abra-electronics.com/batteries-holders/batteries-polymer-lithium-ion/bat-lipo-3.7-200-lithium-ion-polymer-battery-3.7v-200mah.html)
- **DW01 protection IC**, used with a dual N-MOSFET such as 8205A:
  - Over-charge protection 4.25/4.30/4.35 V (min/typ/max); release 4.05/4.10/4.15 V.
  - Over-discharge protection **2.30/2.40/2.50 V**; release 2.90/3.00/3.10 V.
  - Over-current detection 120/150/180 mV across the FETs; short-circuit detection about 1.0–1.4 V at V_CC = 3.0 V.
  - Delays: over-charge 80–200 ms; over-discharge 40–200 ms; over-current 10–20 ms; short circuit 5–50 µs.
  - Supply current 3.0 µA typ / 6.0 µA max at 3.6 V; power-down about 4 µA at 1.8 V; "0V battery charge function available".
  - Source: [DW01 datasheet (DigiKey-hosted)](https://mm.digikey.com/Volume0/opasdata/d220001/medias/docus/7158/5272_DW01.pdf)
- **DW01A variants**: some list 4.28/4.08 V over-charge and 0.16 V over-current, so thresholds depend on vendor — [LCSC DW01A listing](https://www.lcsc.com/product-detail/C18164398.html); [Components101 DW01A](https://components101.com/ics/dw01a-battery-protection-ic)
- **Board charger**:
  - Waveshare's product page for the ESP32-S3-Touch-LCD-1.47 lists an ETA6098 charger — [Waveshare ESP32-S3-Touch-LCD-1.47 product page](https://www.waveshare.com/product/esp32-related/boards-kits/esp32-s3/esp32-s3-touch-lcd-1.47.htm)
  - For the sibling ESP32-C6 1.47" Touch board (same ETA6098), a guide reports ISET 82 kΩ ≈ 2 A (original schematic), 150 kΩ ≈ 1.2 A (datasheet typical) and 360 kΩ ≈ 0.5 A (current shipping revision).
  - The same guide gives 4.2 V charge, termination current about 130 mA and precharge about 200 mA.
  - At 1C maximum, a 0.5 A charge needs a ≥500 mAh cell and 2 A needs ≥2000 mAh. Daily charge should be 0.2C–0.5C.
  - The protection board "shouldn't be used for normal charge termination".
  - Source: [Geekworm ESP32-C6 1.47" battery guide](https://geekworm.com/blogs/news/esp32-c6-lithium-battery-selection-charging-guide)
- **Waveshare 1.28" ESP32-S3 boards**: an ETA6096 with charge current "currently set to 1A", changed by replacing R15 — [Waveshare ESP32-S3-Touch-LCD-1.28 wiki](https://waveshare.com/wiki/ESP32-S3-Touch-LCD-1.28)
- **Generic LCO/LiPo OCV→SOC table** (rested, no load, ≥30 min rest; secondary educational source):

  | OCV | 4.20 V | 4.10 V | 4.00 V | 3.90 V | 3.80 V | 3.70 V | 3.60 V | 3.50 V | 3.40 V | 3.30 V | 3.00 V |
  |---|---|---|---|---|---|---|---|---|---|---|---|
  | SOC | 100 % | 90 % | 78 % | 65 % | 52 % | 38 % | 22 % | 12 % | 5 % | 2 % | 0 % |

  - Voltage under load reads lower by I × R_internal.
  - SOC from voltage is unreliable on the flat 3.6–3.9 V plateau.
  - Source: [Applied-EE fuel gauging and SOC](https://applied-ee.github.io/embedded/docs/power-battery/li-ion-integration/fuel-gauging-and-soc/)
- **Brazil availability** (snapshot, prices change):
  - Magazine Luiza search listed a 500 mAh 2-wire cell "EKP503035P" (Xoss G GPS replacement) at R$ 39,98, with protection not confirmed — [Magazine Luiza search 502035](https://www.magazineluiza.com.br/busca/1+502035/)
  - Magazine Luiza also listed a 503040 600 mAh 2-wire cell at R$ 46,99 — [Magazine Luiza search 503040](https://m.magazineluiza.com.br/busca/503040+2/)
  - Mercado Livre has many generic 3.7 V LiPo sellers, but snippets did not confirm sizes or PCM — [Mercado Livre seller page example](https://www.mercadolivre.com.br/pagina/brlitio)

### Inferences
- **Usable capacity (est.)**: the board's 3.3 V LDO needs headroom, so treat ~3.4–3.5 V under load as the practical "empty" point. By the OCV table, 3.5 V leaves about 12 % and 3.4 V about 5 %. Under the ~50–150 mA load the terminal voltage sits about 15–50 mV lower (100–300 mΩ × I), which moves the cutoff a few % earlier.
  - Budget **~80–85 % of nominal capacity** as usable. Minimum-capacity spec (e.g. 230 of 250 mAh) and aging also reduce it.
  - 200 mAh → ~160–170 mAh
  - 250 mAh → ~200–210 mAh
  - 500 mAh → ~400–425 mAh
- **Autonomy formula**: hours ≈ C_usable / I_avg(battery). Example only, with an assumed I_avg (ESP32-S3 figure from the other researcher): at an average of 40 mA, a 250 mAh cell lasts about 5 h and a 500 mAh cell about 10 h. Peripherals alone, with the screen asleep, add about 2.3 mA (INMP441) + ~0.1 mA (touch) + ~1–1.5 mAh/h (alerts) + ~0.03 mA (sleeping panel).
- **Charge-current mismatch (high priority)**: if the ESP32-S3-Touch-LCD-1.47 charger is set to 0.5 A or more, as on sibling boards, a 200–250 mAh cell would be charged at 2–2.5C or more, against an EEMB max of 1C = 250 mA.
  - Either measure the charge current or read the ISET resistor on the schematic and replace it to get about 0.1–0.2 A (0.5C).
  - Or choose a ≥500 mAh cell (e.g. 503035, Adafruit 1578 class, "charge at 500 mA or less").
  - The ~130 mA termination current reported for the ETA6098 at higher ISET would also end charge early on a small cell. This is safe but reduces capacity.
- **PCM current limit**: the EEMB PCM's 0.3 A constant / 0.8 A for 3 s limit should cover motor (≤~0.2 A peak) + LCD + MCU. Wi-Fi TX bursts of the ESP32-S3 should be checked against it (see the ESP32 notes). Rail sag at a low state of charge may hit brown-out before the PCM trips.
- **Over-discharge thresholds**: DW01-type PCMs only cut at 2.4 V, which is deep over-discharge for LCO cells (one vendor warns of damage below 2.7 V; EEMB rates 2.75 V cut-off).
  - With no fuel gauge on the board, the firmware should read V_BAT through the ADC (the board has a battery-voltage demo).
  - It should enter deep sleep, display off and motor disabled, at about 3.4–3.5 V under load.
- **Cell size choice**:
  - 502030 (250 mAh, 5 g, ≤5.3 mm) or 402030 (200 mAh, ~4 g, 4 mm) fit under a small board on the wrist.
  - 503035 (500 mAh, 10.5 g, 4.75 mm, 29 × 36 mm) doubles autonomy and avoids the charge-rate problem, but needs a larger footprint.
  - Prefer cells with a datasheet that states PCM thresholds (EEMB/Adafruit class) over unbranded marketplace cells.

### Gaps
- Actual ETA6098 ISET value and charge current on the ESP32-S3-Touch-LCD-1.47 not verified (needs schematic or measurement).
- Internal resistance figures for 402030/503035 cells were not found. Only the EEMB pack figure (≤300 mΩ at shipping) is sourced.
- 8205A MOSFET R_DS(on) was not sourced, so the DW01 over-current trip in amps (150 mV / R_DS(on)×2) could not be computed.
- Specific Brazilian maker stores (Eletrogate, Usinainfo, FilipeFlop, Baú da Eletrônica) were not checked. Brazilian listings seldom state PCM thresholds.
- No cell-specific discharge curve was extracted. The OCV table is generic and secondary.

---

## 6. Safety of a Li-Po on the wrist of students: standards, skin temperature, charging temperature, mechanical protection

### Takeaway
Key limits:
- **Skin contact**: IEC 62368-1 sets about 43 °C (43–48 °C depending on the edition's table) for surfaces worn on the body for >8 h, and 48 °C for 1 min–8 h of contact.
- **Charging temperature**: Li-ion/Li-Po charge only between 0 and 45 °C, preferably 10–30 °C.

Recommendations for a student device:
- Use a cell carrying IEC 62133-2 and UN 38.3 reports, with a PCM.
- Never charge on the wrist or unattended.
- Protect the cell mechanically from puncture and pressure, and retire swollen cells.

### Cited Findings
- **IEC 62368-1 touch temperature limits** (as summarised by Electronics Cooling):
  - Devices "worn on body, direct contact, normal use (>8 hr)": **43–48 °C** for metal, glass and plastic.
  - "Held, touched, or worn against body (>1 min, <8 hr)": 48 °C.
  - Short contact (>10 s, <1 min): 51 °C metal / 56 °C glass / 60 °C plastic.
  - Comfort may need about 40 °C for metals.
  - Source: [Electronics Cooling: thermal design for externally worn wearables (2025)](https://www.electronics-cooling.com/2025/07/thermal-design-for-externally-worn-wearable-electronics/)
- **Basis of the limits**: IEC 62368-1 limits are based on ISO 13732-1 and referenced to 25 °C ambient. TS2 limits are TS1 + 10 K — [UL tech brief on touch temperature](https://japan.ul.com/wp-content/uploads/sites/27/2014/06/1_techbrief_touchtemp.pdf)
- **IEC 63203-406-1:2021** is a test method for the contact-surface temperature of wrist-worn wearables worn directly on the skin. It is not a limit table — [BSI: IEC 63203-406-1:2021](https://knowledge.bsigroup.com/products/wearable-electronic-devices-and-technologies-test-method-for-measuring-surface-temperature-of-wrist-worn-wearable-electronic-devices-while-in-contact-with-human-skin-iec-63203-406-1-2021)
- **IEC 62133-2**: covers safety of portable sealed secondary lithium cells and batteries, including Li-polymer. Current edition IEC 62133-2:2017 + AMD1:2021 — [BatteryDesign: IEC 62133-2](https://www.batterydesign.net/legislation-rules-and-regulations/iec-62133-2/)
- **Vibration/shock and UN 38.3 self-certification**: commentary notes the reinstated vibration and shock tests, and that UN 38.3 is self-certified with compliance sometimes lacking — [In Compliance Magazine](https://incompliancemag.com/?p=32747)
- **UN 38.3 test series**: cells undergo T.1–T.6 and T.8; rechargeable batteries T.1–T.5 and T.7 (per a lab report citing UN Manual Rev.7 Amend.1) — [UN 38.3 test report example (JVC)](https://assets.jvc.com/Headphones/2025_Product_Line/Manuals/SG2BT_UN38.3_TR_Draft_WTF23D05097044B001_(051923).pdf)
- **Charging temperature (Battery University)**:
  - Li-ion charge 0–45 °C; discharge −20 to 60 °C.
  - "No charge permitted below freezing" because of lithium plating; reduce current below 5 °C.
  - Fast charge 5–45 °C; preferred 10–30 °C.
  - Heat and gas generation can make pouch cells swell; capacity loss at high temperature is worst at full charge.
  - Source: [Battery University BU-410](https://batteryuniversity.com/article/bu-410-charging-at-high-and-low-temperatures)
- **EEMB cell-level warnings**:
  - Do not pierce, deform or disassemble.
  - Do not leave in a car above 60 °C or charge or discharge there.
  - Do not carry with metal objects such as coins and hairpins.
  - Stop using on abnormal heat, odour, discoloration or deformation.
  - "Store batteries out of reach of children", and guardians should explain handling to younger users.
  - For long storage, keep at 3.7–4.0 V / 50–70 % SOC and cycle every 3 months.
  - Charge 0–45 °C.
  - Under an external short-circuit test the cell may reach up to 150 °C ("maximum temperature: 150").
  - Source: [EEMB LP502030-PCM-LD specification](https://macrogroup.ru/upload/iblock/e3d/mn6d0finupmn2dsbdzdql60028vz1xp7/LP502030.pdf)
- **Adafruit**: hobby Li-Po cells usually have no thermistor; don't charge or operate unattended; inspect battery and wiring regularly — [Adafruit product 1578](https://www.adafruit.com/product/1578)
- **Charger setup**: the protection board must not be relied on for normal charge termination. Charge within the cell's temperature range (0–45 °C for the cited cells) — [Geekworm battery guide](https://geekworm.com/blogs/news/esp32-c6-lithium-battery-selection-charging-guide)

### Inferences
- **Design target for skin temperature**: keep the skin-facing surface at or below about 41–43 °C in continuous wear.
  - Wrist-skin baseline is about 32–34 °C (general physiology, not sourced here).
  - Self-heating from the ~0.2–0.5 W average dissipation is unlikely to exceed this, except during charging or a fault.
  - That makes **no charging while worn** the key rule, together with the charger ISET check in Section 5.
- **Recommended safety package for students**:
  1. Use a protected cell (PCM) from a vendor that provides a datasheet and, ideally, IEC 62133-2 and UN 38.3 reports.
  2. Limit charge current to ≤0.5C.
  3. Charge off-wrist, at room temperature (10–30 °C), not overnight or unattended at first.
  4. Add a firmware low-voltage cutoff at about 3.4–3.5 V.
  5. Enclose the cell in a 3D-printed pocket that does not press on it. Leave about 0.5–1 mm of swelling allowance and cover sharp edges and screw tips. Strain-relieve and insulate the leads and connector, and observe polarity, since brands differ.
  6. Add a visible instruction to retire any puffed cell.
  7. Keep the motor and its PWM ripple currents away from the cell's tabs and PCM.
- **Fuse or PTC (est.)**: the PCM already provides short-circuit protection (≈5–50 µs for DW01). A small PTC or fuse in series is optional extra protection against a PCM failure. It must be sized above the peak load, about 0.3–0.8 A.

### Gaps
- The primary IEC 62368-1 table could not be accessed, and the 43 °C vs 48 °C material/edition split is from a secondary summary. IEC 60601-1 (41 °C applied parts) was not sourced.
- No sourced data on 3D-printing materials (PLA/PETG/ABS softening temperatures, flammability ratings such as UL94) or on enclosure design rules for pouch cells.
- No Brazilian regulatory requirements (INMETRO/ANATEL) for Li-ion in student or educational devices were researched.
- No source on PTC/fuse sizing for single-cell wearables.

---

## 7. Haptic perception and placement: what it means for energy (short/strong vs long pulses)

### Takeaway
The skin needs only about 30 ms to perceive a vibrotactile pulse. Pacinian (RA-II) thresholds fall as stimulus duration grows up to about 1 s.

ERM coin motors, however, need about 40 ms lag plus about 87 ms rise to reach amplitude and about 115 ms to stop. Pulses much shorter than about 150 ms waste energy without reaching full strength, and gaps shorter than about 120 ms blur together. Distinct patterns of moderately short pulses, about 150–400 ms, are both perceptible and energy-efficient. Wrist sensitivity is higher than on the forearm.

### Cited Findings
- A 2025 Scientific Reports study found a consistent minimum of about **30 ms** for perceiving a pulse as a vibration. It tested 40–590 Hz. Threshold summation (lower threshold with longer duration, below 1000 ms) occurs only in the RA-II (Pacinian) channel — [Remache-Vinueza et al. 2025, Sci Rep (PMC)](https://pmc.ncbi.nlm.nih.gov/articles/PMC11814341/)
- Ventral-wrist vibrotactile amplitude and frequency discrimination thresholds were measured at 25, 32, 63, 125 and 250 Hz. The authors note that holding probe contact force constant on the wrist is difficult, so threshold depends on strap pressure — [Czopek et al. 2021, Sensors (PMC)](https://www.ncbi.nlm.nih.gov/pmc/articles/PMC8003066/)
- Vibrotactile detection sensitivity decreases along the dorsal forearm from wrist to elbow — [UXPA Journal study](https://uxpajournal.org/?p=6767)
- 310-103 coin ERM: typical lag 40 ms, rise 87 ms, stop 115 ms, active brake 45 ms (reverse polarity), speed about 12,200 rpm (≈200 Hz) — [PMD 310-103 datasheet](https://precisionmicrodrives.com/cdn/catalog_product/89437681-576e-46e1-97cf-5ae185adeb1c/310-103-datasheet.pdf)

### Inferences
- **Frequency**: a 3 V coin ERM at about 9,000–12,000 rpm (150–200 Hz) sits near the Pacinian sensitivity peak (about 200–250 Hz), which makes it energy-efficient for the wrist. Lowering duty reduces both amplitude and frequency, moving away from the peak. Strength is lost faster than the current saving suggests.
- **Pulse timing**: pulse-on ≥150 ms and pulse-off ≥120–150 ms keep 5 distinct patterns separable with an ERM. Very short "ticks" (<100 ms) would need a kick or overdrive.
  - The low-side BC337 cannot apply reverse-polarity active braking, so the stop time stays about 115 ms.
- **Energy trade-off (est.)**: at a fixed pattern, energy ≈ I × t. A 2.7 s pattern at about 70 mA costs about 0.05 mAh, while a 0.75 s pattern costs about 0.015 mAh. Both are smaller than the 8 s backlight boost (~0.07 mAh).
  - Optimising display-on time saves more than shortening vibration.
  - Keep vibration at full strength (duty compensated to about 3 V) rather than weaker but longer.
- **Placement**: mount the motor in firm contact with the skin, glued to the enclosure floor that faces the skin, and use a snug strap. Contact pressure strongly affects perceived intensity (Czopek). The ventral or dorsal wrist is preferable to the forearm.

### Gaps
- No study was found that measures detection thresholds with an actual coin ERM in a wristband, or compares short-strong vs long-weak ERM pulses for energy per perceived intensity.
- No sourced data on deaf users' specific haptic preferences or alarm-recognition rates for multi-pattern ERM codes.
- No sourced dorsal vs ventral wrist comparison for alert detection.
