# Waveshare ESP32-S3-Touch-LCD-1.47: power path, regulation, charging, and single-cell Li-Po behavior

Method note: the Waveshare schematic PDF is vector-only, so WebFetch could not read it. I downloaded it through WebFetch and extracted the text strings locally (zlib + text operators). Facts marked "schematic text" come from that extraction. The extraction gives component names, values, pin names and net labels. It does **not** give wire geometry, so pin-to-net mapping is not always certain; where it is not, this is noted. All other datasheets were read the same way (pypdf) or through web pages. Date of research: 2026-12-09.

Common symbols used in the calculations:
- VBAT_oc: open-circuit (resting) cell voltage.
- I3: current drawn from the 3.3 V rail. Im: ERM motor current.
- R_src: cell DCIR + cell protection PCB + wire/connector.
- R_Q1: AO3401 on-resistance. R_do: LDO dropout resistance.

---

## 1. Power-path topology as actually drawn (schematic verification)

### Takeaway
The schematic confirms the topology in the brief:
- USB VBUS feeds VCC5V through Schottky D1 (MBR230LSFT1G).
- The battery feeds VCC5V through P-FET Q1 (AO3401), whose gate is on VBUS and pulled down by R20 10 kΩ.
- VCC5V feeds VCC3V3 through U4 (ME6217C33M5G).
- U3 is an **ETA6098** switching charger. It has a PMID pin, R18 = 82 kΩ on ISET, a 2.2 µH / 1.9 A inductor, and STAT driving only LED1.
- The board has **no** battery-protection IC, **no** power switch and **no** NTC.

### Cited Findings
- Charger: U3 ETA6098, pins VIN(1), PMID(2), PGND(3), SW(5), BATS(6), AGND(7, 10, 11), ISET(8), STAT(9). Pin 4 does not appear in the text (probably NC). Parts around it: C17 1 µF on VBUS/VIN, R18 82K, L3 "2.2uH 1.9A 2520", C19 10 µF, C18 22 µF — [Waveshare schematic, text extracted](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-1.47/ESP32-S3-Touch-LCD-1.47-Schematic.pdf)
- LDO: U4 ME6217C33M5G, pins VIN(1), GND(2), CE(3), NC(4), VOUT(5), with C20 10 µF and C21 10 µF to GND. The output net is VCC3V3 — [schematic](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-1.47/ESP32-S3-Touch-LCD-1.47-Schematic.pdf)
- Power path: Q1 AO3401 with nets VBUS, VBAT and VCC5V, plus R20 10K to GND. D1 MBR230LSFT1G sits between VBUS and VCC5V — [schematic](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-1.47/ESP32-S3-Touch-LCD-1.47-Schematic.pdf)
- Battery voltage sense: R19 200K and R21 100K to GND. C22 100 nF sits on the BAT_ADC net, and C23 100 nF is also present. Net BAT_ADC is grouped with IO12 in the netlist annotations — [schematic](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-1.47/ESP32-S3-Touch-LCD-1.47-Schematic.pdf)
- Battery input: a 2-pin "BAT" element with C3 10 nF, C4 1 µF and ED1 ESD5451N (an ESD/TVS diode). LED1 runs through R22 3K from VBAT. LED2 runs through R23 2.2K, and the nearby net labels are "USB / VBUS / VCC5V", so its supply rail cannot be resolved from the text — [schematic](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-1.47/ESP32-S3-Touch-LCD-1.47-Schematic.pdf)
- The only buttons are Key1 and Key2 (BOOT/RESET). The parts list contains no DW01/8205-type protection IC and no switch — [schematic](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-1.47/ESP32-S3-Touch-LCD-1.47-Schematic.pdf). The product page's labelled parts are: ESP32-S3R8, antenna, 16MB Flash, "ME6217C33M5G: Low dropout regulator, 800mA output (Max.)", ETA6098, TF slot, RESET button, BOOT button and Type-C — [Waveshare product page](https://www.waveshare.com/esp32-s3-touch-lcd-1.47.htm)
- USB-C has R16 and R17 at 5.1K (CC pull-downs, so the board is a sink only and draws "Default USB" current unless the source advertises more). External flash U2 is a W25Q128JVSIQ on VDD_SPI. Backlight: T1 8050, R13 1K base and R12 10R, net LEDK — [schematic](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-1.47/ESP32-S3-Touch-LCD-1.47-Schematic.pdf)
- A third-party reseller describes the same power circuit on the sister board ESP32-C6-Touch-LCD-1.47: "AO3401 and MBR230LSFT1G … form the power paths from USB and the battery to the system supply". It adds that the circuit "supports USB-powered operation, battery charging, and battery-powered operation after USB is disconnected" — [Geekworm guide](https://geekworm.com/blogs/news/esp32-c6-lithium-battery-selection-charging-guide)

### Inferences
- Q1 has to be oriented with drain on VBAT and source on VCC5V. Then the body diode points VBAT→VCC5V and blocks USB-derived VCC5V (about 4.6–4.7 V) from flowing back into the cell. The text extraction cannot show pin geometry, but Geekworm reports correct operation. **Verify with a meter:** with USB connected and the battery removed, VBAT should not rise to about 4.3–4.6 V through Q1.
- The ETA6098 PMID pin implies an internal reverse-blocking FET between VIN and the buck high-side switch, which is the usual buck-charger architecture. That stops the battery from back-feeding VBUS through the high-side body diode. This matters: if VBUS were back-powered, Q1's gate would be pulled high and the board would not run from battery. Inferred, not confirmed by an ETA6098 datasheet.
- CE pin wiring is not visible in the text. It is presumably tied to VIN, which means the board has no enable/UVLO control on the 3.3 V rail.

### Gaps
- Exact pin-to-net mapping of Q1 and LED2, and the rail LED2 hangs on (VBUS, VCC5V or VCC3V3), could not be resolved from the text extraction. A visual check of the schematic or the PCB is needed.
- The physical battery connector part (for example MX1.25 or JST-SH) is not named in the extracted text.

---

## 2. ME6217 LDO + AO3401: minimum usable VBAT and capacity lost

### Takeaway
At about 100 mA average with no RF peaks, the 3.3 V rail stays in regulation down to VBAT ≈ 3.40–3.45 V and stays ≥ 3.0 V down to ≈ 3.10–3.15 V. That costs almost no Li-Po capacity.

With 400–500 mA Wi-Fi TX peaks, plus an ERM start on the same cell, the rail dips below 3.0 V once resting VBAT falls under ≈ 3.45–3.5 V (nominal parameters) or ≈ 3.7 V (pessimistic parameters). Most of the loss comes from LDO dropout (about 0.6 Ω effective) and cell/connector resistance, not from Q1.

### Cited Findings
- ME6217C33M5G datasheet values:
  - Output current 800 mA; dropout "180mV@(300mA)"; PSRR 65 dB at 1 kHz; max input 7 V; SOT-23-5 — [Octopart listing (search snippet)](https://octopart.com/part/microne/ME6217C33M5G)
  - JLCPCB C427602 confirms 800 mA, 180 mV at 300 mA, 65 dB at 1 kHz, over-current protection, thermal shutdown and enable control. It lists "standby current 100uA" (term ambiguous) and "Voltage - Supply 6.5V" — [JLCPCB part page](https://jlcpcb.com/partdetail/421842-ME6217C33M5G/C427602)
- AO3401 (Rev 6.1, Feb 2024):
  - RDS(on) at VGS = −4.5 V: typ 47 mΩ, max 60 mΩ. At VGS = −2.5 V: typ 60 mΩ, max 85 mΩ. At VGS = −10 V: max 50 mΩ.
  - VGS(th) −0.5 / −0.9 / −1.3 V (min/typ/max).
  - Body diode VSD typ −0.7 V, max −1 V at IS = 1 A. VGS max ±12 V. ID −4 A. IDSS −1 µA max.
  - RθJA 70 / 100 °C/W (t ≤ 10 s) and 90/125 °C/W steady state.
  - Source: [AOS AO3401 datasheet](https://www.aosmd.com/pdfs/datasheet/AO3401.pdf)
- ESP32-S3 digital and analog supplies have "an operating voltage range of 3.0 V ~ 3.6 V". A single 3.3 V supply should provide "no less than 500 mA". With 3.3 V flash/PSRAM, VDD_SPI is fed from VDD3P3_RTC "through a 14 Ω resistor", and VDD3P3_RTC should be kept above 3.0 V — [Espressif ESP32-S3 HW design guidelines](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32s3/schematic-checklist.html)
- Li-Po discharge profile: "The voltage starts at 4.2 maximum and quickly drops down to about 3.7V for the majority of the battery life. Once you hit 3.4V the battery is dead and at 3.0V the cutoff circuitry disconnects the battery" — [Adafruit Li-ion & LiPoly guide](https://cdn-learn.adafruit.com/downloads/pdf/li-ion-and-lipoly-batteries.pdf)

### Inferences (calculations; assumptions labelled)
Assumptions:
- **A1** LDO dropout scales roughly ohmically: R_do = 0.18 V / 0.30 A = **0.60 Ω** (nominal). For max-spec plus temperature, use ×1.5 = **0.90 Ω** (pessimistic). This puts dropout at about 60 mV at 100 mA, 240 mV at 400 mA and 300 mV at 500 mA (450 mV pessimistic).
- **A2** Q1 is enhanced by VGS ≈ −VBAT, which is −3.3 to −4.2 V on battery. R_Q1 sits between the −2.5 V and −4.5 V figures: **0.060 Ω** nominal, **0.085 Ω** pessimistic (max at −2.5 V). At 500 mA that is only 30–43 mV of drop and 15–21 mW of dissipation, so Q1 is not a limiting element.
- **A3** R_src = cell DCIR (small 200–500 mAh Li-Po, 0.1–0.3 Ω, per the brief) + protection PCB + connector/wires. Nominal **0.25 Ω**, pessimistic **0.40 Ω**.
- **A4** Only DC analysis is meaningful. The 10 µF LDO caps cannot ride through a ms-scale TX burst: ΔV = 0.4 A × 1 ms / 20 µF = 20 V, so the caps give essentially no hold-up.

Formula, valid once the LDO is in dropout:

V3V3 ≈ VBAT_oc − (I3 + Im)·R_src − I3·(R_Q1 + R_do)

which gives

VBAT_min = V3V3_target + (I3 + Im)·R_src + I3·(R_Q1 + R_do)

| Scenario | I3 | Im | VBAT_min for V3V3 ≥ 3.0 V (nominal / pessimistic) | VBAT_min for full 3.3 V regulation (nominal) |
|---|---|---|---|---|
| Light average load | 0.10 A | 0 | 3.0+0.025+0.066 = **3.09 V** / 3.0+0.04+0.0985 = **3.14 V** | **3.39 V** |
| Average + motor running | 0.10 A | 0.08 A | 3.0+0.045+0.066 = **3.11 V** / 3.0+0.072+0.0985 = **3.17 V** | 3.41 V |
| Wi-Fi TX peak | 0.40 A | 0 | 3.0+0.10+0.264 = **3.36 V** / 3.0+0.16+0.394 = **3.55 V** | 3.66 V |
| Wi-Fi TX peak | 0.50 A | 0 | 3.0+0.125+0.33 = **3.46 V** / 3.0+0.20+0.4925 = **3.69 V** | 3.76 V |
| TX peak + motor start | 0.50 A | 0.12 A | 3.0+0.155+0.33 = **3.49 V** / 3.0+0.248+0.4925 = **3.74 V** | 3.79 V |

- **Capacity below the floor.** Adafruit treats 3.4 V as "dead", so a 3.1–3.4 V floor (light loads) forfeits essentially nothing. A 3.45–3.5 V floor (nominal, with TX peaks) probably forfeits only a few percent; my estimate is about 5–10%, but no fetched source gives an exact SoC/V table.
- The pessimistic 3.7 V floor sits on the plateau that holds "the majority of the battery life". In that case a **large fraction (tens of percent)** of capacity would only be usable with RF peaks causing out-of-spec dips. The real R_src and R_do must therefore be measured on hardware. A practical test: log VCC3V3 minima with a scope during TX at several VBAT values.
- **Mitigations:**
  - Cap Wi-Fi TX power with `esp_wifi_set_max_tx_power`, which lowers peak current.
  - Prefer BLE or short Wi-Fi sessions.
  - Use a larger or lower-DCIR cell, and short, thick battery leads.
  - Do not start the ERM during a Wi-Fi transmission.
- **Brownout reference** (see section 7): V3V3 does not reach the default 2.44 V brownout level until VBAT_oc ≈ 2.44 + 0.485 = **2.93 V** (nominal) to 2.44 + 0.74 = **3.18 V** (pessimistic) in the worst transient. That leaves a band of roughly 3.0–3.7 V VBAT in which the SoC can run **below its 3.0 V spec without being reset**.
- **LDO thermal.**
  - **A5:** SOT-23-5 RθJA ≈ 200–250 °C/W (typical for the package; the ME6217 value was not found).
  - On USB, VCC5V ≈ 5.0 − ~0.35 V (D1, **A6**: Schottky Vf 0.3–0.4 V, not datasheet-verified) ≈ 4.65 V. At 100 mA average, P = (4.65 − 3.3) × 0.1 = 0.135 W, a rise of about 27–34 °C (fine). At 300 mA sustained, P = 0.405 W, a rise of about 80–100 °C, which risks thermal shutdown. That case is avoided only because the RF peaks are short.
  - On battery (3.7 V), P = 0.4 × 0.1 = 0.04 W, which is negligible.

### Gaps
- No ME6217 datasheet text was readable (the LCSC/JLC PDFs were blocked or empty, and elecfans returned HTTP 468). The following are therefore unverified: dropout at 100/500/800 mA, max (not typ) dropout, quiescent current (typical ME62xx parts are tens of µA, not confirmed), current limit, thermal shutdown temperature and RθJA.
- Measured DCIR of the specific cell chosen for the wristband.
- ESP32-S3 TX current figures from the datasheet were not fetched. The 400–500 mA board peak in the brief is used as a scenario assumption.
- The ESP32-S3R8 in-package PSRAM is 3.3 V (the "V" suffix variants are 1.8 V). This is from general knowledge and was not re-fetched. If it holds, the 14 Ω VDD_SPI path makes the 3.0 V floor a hard requirement for PSRAM/flash integrity.

---

## 3. AO3401 power-path behaviour: ideal-diode action, reverse conduction, USB plug/unplug glitches

### Takeaway
The gate-on-VBUS / 10 kΩ pull-down P-FET is a standard "load-sharing" switch, not a true ideal diode. On battery it is fully on (VGS ≈ −VBAT ⇒ 47–85 mΩ). With USB present it is off, and its body diode is reverse-biased by about 0.4–0.6 V, so no USB current flows back into the cell.

The weak points are the transitions. For several ms after unplug, the load runs through the body diode (−0.7 to −1 V drop). At low SoC, combined with a TX burst, that can push the 3.3 V rail into brownout.

### Cited Findings
- VGS(th) is −0.5 / −0.9 / −1.3 V; RDS(on) values as in section 2; body diode VSD typ −0.7 V, max −1 V at IS = 1 A; Ciss 645 pF; Qg(4.5 V) 7 nC — [AO3401 datasheet](https://www.aosmd.com/pdfs/datasheet/AO3401.pdf)
- C17 is 1 µF on VBUS/charger VIN, R20 is 10 kΩ from the gate/VBUS to GND, and C20/C21 are 10 µF each around the LDO — [schematic](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-1.47/ESP32-S3-Touch-LCD-1.47-Schematic.pdf)
- The ESP32-S3 HW guide warns about "slow power rise or fall, such as during battery charging", where an RC on CHIP_PU may not meet timing. It recommends a supervisor with a threshold of about 3.0 V for unstable supplies. Minimum timings are tSTBL = 50 µs and tRST = 50 µs — [Espressif HW guidelines](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32s3/schematic-checklist.html)

### Inferences
- **USB present (steady state).** VCC5V ≈ VBUS − Vf(D1) ≈ 4.6–4.7 V (A6), so VGS(Q1) = VBUS − VCC5V ≈ +0.3–0.4 V and the channel is off. The body diode (VBAT→VCC5V) sees VBAT − VCC5V ≈ 4.2 − 4.65 = −0.45 V, so it is reverse-biased. There is no reverse conduction into the cell, and all of the system load comes from USB through D1.
  - Even with a weak USB source sagging to 4.5 V (VCC5V ≈ 4.15 V), the body diode sees only about +0.05 V, so there is no significant conduction.
- **USB plug-in.** As VBUS rises, Q1 turns off once VBUS > VCC5V − 0.9 V. D1 only conducts once VBUS > VCC5V + 0.3 V, so Q1 turns off *before* D1 conducts. There is no shoot-through or back-charging. Over the short window in between, the load runs from VBAT through the body diode, which drops VCC5V by about 0.6–0.7 V for roughly the VBUS rise time (typically sub-ms to a few ms). That is harmless at high SoC.
- **USB unplug.** Once D1 stops conducting, VCC5V falls until the body diode clamps it at VBAT − 0.6…0.9 V. The gate (= VBUS) then decays through R20 with τ ≈ 10 kΩ × (C17 1 µF + other VBUS capacitance; assumed 1–2 µF) ≈ 10–20 ms. The charger's input current helps until its UVLO.
  - Q1 starts to conduct once VBUS < VCC5V − 0.9 V (about 2.2 V at VBAT = 3.7 V), after roughly τ·ln(3.1/2.2) ≈ 3–7 ms. It is well enhanced (VGS ≤ −2.5 V) after roughly τ·ln(3.1/0.6) ≈ 16–33 ms.
  - Rail during this window, at 100 mA: V3V3 ≈ VBAT − 0.7 − 0.06. VBAT 4.0 V gives ≈ 3.24 V (OK). VBAT 3.6 V gives ≈ 2.84 V (below spec, above the 2.44 V brownout).
  - Rail during this window, with a 0.5 A TX burst: V3V3 ≈ 3.6 − 0.9 − 0.30 − 0.125 ≈ **2.28 V**, so a **brownout reset is likely**.
  - Conclusion: unplugging USB at low SoC during Wi-Fi activity is a plausible reset cause.
- **Mitigations:**
  - Lowering R20 (for example to 4.7 kΩ) shortens the window but wastes more VBUS current (about 1 mA at 5 V).
  - A small P-FET or ideal-diode controller, or a dedicated power-path load switch, would remove the body-diode interval.
  - In firmware, tolerate one reset on unplug (persist state in RTC memory/NVS).
- **Q1 and D1 leakage on battery.** D1 (Schottky) is reverse-biased by about VBAT. Its leakage flows into R20 and raises VBUS/gate slightly (10 µA → 0.1 V). Q1 stays on even with hundreds of µA of leakage (VGS stays ≤ −2.5 V). The leakage is, however, a small battery drain (section 5).

### Gaps
- MBR230LSFT1G datasheet (Vf vs If, reverse leakage vs temperature) was not fetched. A6 is an assumption.
- No oscilloscope captures exist of plug/unplug transients on this board. Total VBUS capacitance is unknown.

---

## 4. ETA6098 charger: charge current with R18 = 82 kΩ, termination, NTC, thermal, load sharing

### Takeaway
The schematic's 82 kΩ ISET corresponds to a **2 A fast-charge current**: two independent indications are the ETA6098 V1.1 datasheet as quoted by Geekworm, and the sibling ETA6096 datasheet. That is far too high for a wrist-size Li-Po (6–10C for a 200–300 mAh cell).

Geekworm reports that **currently shipping** units of the sister C6-LCD-1.47 board use 360 kΩ (≈ 0.5 A) and that the schematic was not updated. **R18 on the actual S3 board must be measured.**

Other properties:
- The ETA6098 has no NTC/TS input.
- With USB present the system runs from VBUS via D1, so the charger only charges the battery node. That node also carries our motor, the 300 kΩ divider and LED1.

### Cited Findings
- From the ETA6098 V1.1 datasheet, as quoted:
  - "uses an external resistor on its ISET pin to set the current during the fast-charge constant-current stage".
  - 82 kΩ → 2 A and 150 kΩ → 1.2 A (typical).
  - "typical precharge current of 200mA and a termination current of 130mA".
  - "Do not extrapolate an exact value from a single data point using simple proportions".
  - For the C6 sister board: "The published schematic specifies 82kΩ for R18". "As of publication, units currently shipping use a 360kΩ resistor and a 0.5A charging setting". The schematic "has not yet been updated".
  - Source: [Geekworm battery/charging guide (secondary source)](https://geekworm.com/blogs/news/esp32-c6-lithium-battery-selection-charging-guide)
- Sibling part ETA6096 (2.5 A, 32 V input standoff, DFN3x3-10): "A 2A fast charge current can be achieved by setting the resistor to be 82K", with an ISET voltage of 0.8 V. This corroborates the 82 kΩ ↔ 2 A mapping in the family — [ETA6096 datasheet on LCSC (search snippet)](https://wmsc.lcsc.com/wmsc/upload/file/pdf/v2/lcsc/2307171444_etasolution-ETA6096D3K_C7465538.pdf)
- Geekworm's guidance for the sister board:
  - Use a 1S Li-ion/LiPo with 4.2 V charge voltage.
  - "At a maximum charge rating of 1C, 2A requires at least 2000mAh".
  - For the 0.5 A revision, use a "500mAh single-cell lithium battery rated for at least 1C charging".
  - Choose a pack with "overcharge, overdischarge, overcurrent, and short-circuit protection".
  - Source: [Geekworm](https://geekworm.com/blogs/news/esp32-c6-lithium-battery-selection-charging-guide)
- Adafruit: "Never charge a battery faster than 1C … and we suggest staying at or below 0.5C". Charge temperature should usually be about 0–50 °C, "sometimes handled by the charger" — [Adafruit guide](https://cdn-learn.adafruit.com/downloads/pdf/li-ion-and-lipoly-batteries.pdf)
- The ETA6098 pins in the schematic are VIN, PMID, PGND, SW, BATS, AGND, ISET and STAT. There is **no TS/NTC pin**. STAT drives LED1 (from VBAT via R22 3 kΩ) and is not routed to a GPIO — [schematic](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-1.47/ESP32-S3-Touch-LCD-1.47-Schematic.pdf)
- Analogue only, from a different ETA part (ETA6093, SOT23-5 charger + boost): charging thermal-regulation threshold 85 °C and thermal shutdown 150 °C — [ETA6093 datasheet (elecfans mirror)](https://file1.elecfans.com/web3/M00/34/4B/wKgZO2jqt4eAXDGSAAkgxzP0nH8082.pdf)

### Inferences
- **C-rate check:**

  | ICHG | 150 mAh | 300 mAh | 500 mAh |
  |---|---|---|---|
  | 2 A (82 kΩ) | 13C | 6.7C | 4C |
  | 0.5 A (360 kΩ) | 3.3C | 1.7C | 1.0C |

  For a wristband cell of about 150–400 mAh, even the 0.5 A revision exceeds the recommended ≤ 1C, and Adafruit suggests ≤ 0.5C. Either fit a cell of at least 500 mAh rated at 1C charge, or change R18.
- **Implied ISET constant.** 82k × 2 A = 164 kΩ·A; 150k × 1.2 A = 180; 360k × 0.5 A = 180. So roughly ICHG ≈ (165–180 kΩ·A) / R18. Extrapolating (unverified, and possibly outside the IC's supported range): 0.25 A → about 700 kΩ, and 0.15 A → about 1.1–1.2 MΩ. Confirm against the official ETA6098 table before changing R18.
- **Precharge and termination at small capacities.** If precharge (200 mA) and termination (130 mA) are fixed or scale with ISET, a 150–300 mAh cell sees a 0.7–1.3C "precharge" when deeply discharged. Termination would also be early (≈ 0.4–0.9C), so the cell is undercharged. Lowering ICHG probably scales these down too (typical charger behaviour, not confirmed for ETA6098).
- **USB input budget.** At 2 A charge, the input draw is about 4.2 V × 2 A / (5 V × 0.9 assumed efficiency) ≈ 1.9 A, plus the system load through D1. The USB-C 5.1 kΩ Rd makes the board a plain sink. A USB 2.0/3.x PC port (nominal 0.5/0.9 A, general USB knowledge) may sag or trip. Unless the ETA6098 has input-voltage DPM (unknown), VBUS sag also hits the system rail via D1 and can reset the ESP32 while charging from a laptop.
- **Load sharing.** With USB present, the 3.3 V system is fed from VBUS→D1→VCC5V and not from the charger output. The charger therefore sees only battery current, plus loads on VBAT: the divider (≈ 14 µA), LED1 (≈ 0.6 mA while charging) and **the ERM motor**.
  - If the motor runs during the CV phase, total current stays above the 130 mA termination level longer, which delays termination. In CC phase it just reduces net cell current. This is harmless if motor use while charging is brief.
  - With USB and no battery, the system still runs from VBUS. The charger output will probably hiccup or toggle STAT/LED1 (not confirmed).
- **No NTC.** There is no temperature-qualified charging, which matters for a wrist-worn device. At most the IC's own thermal regulation (probably around 85–120 °C die, unconfirmed) limits current. Firmware cannot see charge state, since STAT is not on a GPIO. A rising VBAT reading above about 4.1 V, or a positive dV/dt, is the only indirect sign.

### Gaps
- **The official ETA6098 datasheet could not be retrieved** (no hits on LCSC, the ETA site or searches). The following are unconfirmed for the ETA6098 itself: ISET formula/table, charge-voltage accuracy, recharge threshold, safety timer, input OVP range, VINDPM, thermal-regulation temperature, battery-absent behaviour, STAT logic and battery leakage with VIN absent. The 82 kΩ = 2 A mapping rests on a secondary source plus a sibling-part datasheet.
- Whether the ESP32-S3-Touch-LCD-1.47 (as opposed to the C6 board) also shipped with a changed R18 is unknown. Measure it.

---

## 5. Battery protection, over-discharge, quiescent drains, no on/off switch, storage

### Takeaway
The board has **no protection IC, no UVLO and no power switch**. With a battery attached, it keeps drawing current until the cell's own protection PCB (if fitted) disconnects. ESP32 brownout (2.44 V default) only triggers at VBAT ≈ 2.5–2.6 V under light load, which is below Li-Po safe limits.

Even in deep sleep, the fixed drains are:
- about 12–14 µA for the divider;
- the LDO's Iq (≈ 50–100 µA, unverified);
- leakages;
- possibly about 0.6–0.8 mA if LED2 sits on VCC5V or VCC3V3.

A cell left attached will be flattened in weeks to months. **Use only protected cells and add a series switch or disconnect for storage.**

### Cited Findings
- No DW01/8205-style protection IC and no switch appear in the schematic. The only keys are BOOT/RESET. The ESD5451N on BAT is the only protection part — [schematic](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-1.47/ESP32-S3-Touch-LCD-1.47-Schematic.pdf); [product page parts list](https://www.waveshare.com/esp32-s3-touch-lcd-1.47.htm)
- Adafruit's safety rules:
  - "Do not discharge them below their minimum safe voltage (say 3.0V) — usually taken care of by any on-cell protection circuit".
  - "you must check the datasheet or product image to verify that a protection circuit is attached".
  - Source: [Adafruit guide](https://cdn-learn.adafruit.com/downloads/pdf/li-ion-and-lipoly-batteries.pdf)
- Geekworm recommends a pack with overcharge, overdischarge, overcurrent and short-circuit protection. The protection board "should not be used as the normal charge-termination mechanism" — [Geekworm](https://geekworm.com/blogs/news/esp32-c6-lithium-battery-selection-charging-guide)
- ME6217 "standby current 100uA" per the JLCPCB listing (the term is ambiguous) — [JLCPCB](https://jlcpcb.com/partdetail/421842-ME6217C33M5G/C427602)
- AO3401 IDSS max −1 µA at VDS = −30 V — [AO3401 datasheet](https://www.aosmd.com/pdfs/datasheet/AO3401.pdf)
- Default ESP32-S3 brownout level: 2.44 V — [ESP-IDF v5.1 Kconfig (esp32s3)](https://raw.githubusercontent.com/espressif/esp-idf/release/v5.1/components/esp_system/port/soc/esp32s3/Kconfig.system)

### Inferences (drain budget, battery only, ESP32 in deep sleep)

| Drain | Calculation | Current |
|---|---|---|
| R19+R21 divider | 4.2 V / 300 kΩ; 3.7 V / 300 kΩ | 14.0 µA; 12.3 µA |
| LDO Iq (ME6217) | unverified; JLC "100 µA" | ~50–100 µA (assumption) |
| R20 (VBUS pull-down) | VBUS ≈ 0 on battery | ~0 (plus D1 leakage through it, µA-range, assumption) |
| LED1 (charge LED) | STAT idle, presumably open | ~0 (leakage only, unverified) |
| LED2 (R23 2.2 kΩ) | if on VCC5V: (3.7 − 1.9)/2200; if on VCC3V3: (3.3 − 1.9)/2200; if on VBUS: 0 | 0.82 mA / 0.64 mA / 0 |
| Charger BAT leakage, VIN absent | unknown | gap |
| ESP32-S3 deep sleep, flash, PSRAM, LCD/touch controller, INMP441, backlight off | not researched here | gap (covered by firmware notes) |

- **Run-to-empty from full, 300 mAh cell (ignoring self-discharge):**
  - About 0.15 mA total → 300 / 0.15 = 2000 h ≈ **83 days**.
  - If LED2 is on a battery-fed rail, about 0.9 mA → 333 h ≈ **14 days**.
  - At "on but idle" currents (tens of mA), it is hours to a day.
- **Over-discharge sequence with no UVLO:**
  1. As VBAT falls below about 3.4 V, the LDO enters dropout and V3V3 ≈ VBAT − I·(R_Q1 + R_do).
  2. The SoC keeps running below its 3.0 V spec until brownout at V3V3 ≈ 2.44 V, which is VBAT ≈ 2.5–2.6 V at light load.
  3. A timer-woken deep-sleep firmware will keep waking, and may boot-loop on brownout, draining the cell further.
  4. Only the cell's protection PCB (typically 2.4–3.0 V; Adafruit says 3.0 V) stops it.
  5. An **unprotected cell can be driven to near 0 V** by the always-on drains above. Permanent damage is then likely, and recharging a deeply discharged cell is a safety hazard.
- **Firmware must implement a soft UVLO:**
  - At VBAT ≤ ~3.3–3.35 V (rest), go to deep sleep with all wake sources disabled except a button.
  - There is no VBUS-detect GPIO, so a long timer is the only way to notice USB.
  - Even then, the ~65–115 µA floor continues. Long-term storage still needs a **hardware disconnect**: unplug the battery, or put a slide switch in series with BAT+ between the connector and the board.
- **Storage.** Store the cell disconnected at partial charge, about 3.7–3.85 V (common hobby guidance; see section 8 for sourcing caveats).
- **Reverse polarity.** The board has no reverse-polarity protection; ED1 ESD5451N will clamp and conduct. 2-pin Li-Po connectors (JST-PH, MX1.25, JST-SH) are sold with both polarities, so check polarity with a meter before first connection.

### Gaps
- LDO Iq, D1 reverse leakage, charger battery leakage, and the LED2 rail could not be confirmed. Measure the board's battery-side current in deep sleep with a µA meter.
- No ETA6098 battery-leakage figure was found.

---

## 6. What Waveshare documents about the battery (connector, recommended cell, capacity, charge current)

### Takeaway
Waveshare's public pages (wiki, docs.waveshare.com and the product page) **do not** document the battery connector type, a recommended cell, a maximum capacity or the charge current. They only show:
- that the board supports a battery (a "BAT" tick in the comparison table);
- that the charger is an ETA6098;
- a demo that reads battery voltage.

No battery is included in the package.

### Cited Findings
- Wiki: there is no battery connector, recommended battery, charge current or power-consumption data. The 04_lvgl_battery demo will "create a 1000ms timer to obtain the data of the adc and convert the data into a voltage". `bsp_battery_init()` is called by the factory demo — [Waveshare wiki](https://www.waveshare.com/wiki/ESP32-S3-Touch-LCD-1.47)
- docs.waveshare.com has no battery or connector text. The interface and dimension sections are images only — [Waveshare docs](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.47)
- Product page:
  - A "BAT" column tick, and ETA6098 listed without explanation.
  - The ME6217 is described as "Low dropout regulator, 800mA output (Max.)".
  - Package contents are the board plus headers, with no battery included.
  - Source: [Waveshare product page](https://www.waveshare.com/esp32-s3-touch-lcd-1.47.htm)
- A third-party reseller (Geekworm) for the sister C6 board specifies a 1S 3.6/3.7 V, 4.2 V-charge cell. It recommends 500 mAh / ≥ 1C for the 0.5 A revision and ≥ 2000 mAh for the 2 A configuration — [Geekworm](https://geekworm.com/blogs/news/esp32-c6-lithium-battery-selection-charging-guide)

### Inferences
- Because R18 may be 82 kΩ (2 A) on schematic-faithful units, the small cell a wristband needs is **incompatible with the board as drawn**. Rework R18 to about 0.5C of the chosen cell, or confirm a shipped higher value. Without that, the design is not safe.

### Gaps
- Battery connector type and pitch are not documented in any text source found. Check visually (Waveshare commonly uses MX1.25 2-pin on similar boards, but this is unverified for this board).
- No official Waveshare statement on maximum battery capacity, charge current or charge time was found.

---

## 7. Brownout/reset risk: Wi-Fi TX burst on 3.3 V plus ERM start on VBAT

### Takeaway
The ERM itself adds little: about 0.12 A × 0.25–0.4 Ω ≈ 30–50 mV of extra sag. The dominant terms are LDO dropout and cell/connector resistance at 400–500 mA TX peaks.

With the default ESP32-S3 brownout (level 7, ≈ 2.44 V), a **reset** is only expected at VBAT ≈ 2.9–3.2 V during combined peaks, or at about 3.6 V during a USB-unplug transient. Below roughly 3.5–3.7 V, however, peaks will take the rail **under the 3.0 V spec without a reset**. That is a reliability risk (PSRAM/flash on the 14 Ω VDD_SPI path, RF calibration), not a safe operating mode.

### Cited Findings
- ESP32-S3 brownout: default `ESP_BROWNOUT_DET_LVL_SEL_7` = "2.44V". The levels are 2.44 / 2.56 / 2.67 / 2.84 / 2.98 / 3.19 / 3.30 V (levels 7…1). The Kconfig says "The voltage levels here are estimates" and that the level may vary between chips — [ESP-IDF v5.1 Kconfig.system (esp32s3)](https://raw.githubusercontent.com/espressif/esp-idf/release/v5.1/components/esp_system/port/soc/esp32s3/Kconfig.system)
- ESP32-S3 supply range is 3.0–3.6 V, and the supply should provide ≥ 500 mA. VDD_SPI at 3.3 V comes via 14 Ω from VDD3P3_RTC, and VDD3P3_RTC should be kept > 3.0 V. A supervisor at about 3.0 V is recommended for unstable supplies — [Espressif HW guidelines](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32s3/schematic-checklist.html)
- ME6217 PSRR is 65 dB at 1 kHz — [JLCPCB](https://jlcpcb.com/partdetail/421842-ME6217C33M5G/C427602)

### Inferences
- **Sag from the motor start alone**, at 0.12 A:
  - Through R_src: 0.03 V (nominal) / 0.048 V (pessimistic).
  - It reaches V3V3 only when the LDO is already in dropout. In regulation, the LDO rejects it (65 dB at 1 kHz ⇒ 30 mV × 10^(−65/20) ≈ 17 µV).
- **Combined worst case** (TX 0.5 A + motor start 0.12 A), from the section 2 table:

  | VBAT_oc | V3V3 nominal | V3V3 pessimistic | Status |
  |---|---|---|---|
  | 3.80 V | 3.80 − 0.485 = 3.315 → regulated 3.3 V | 3.80 − 0.74 = 3.06 V | OK |
  | 3.60 V | 3.115 V | 2.86 V | pessimistic case out of spec |
  | 3.40 V | 2.915 V | 2.66 V | out of spec |
  | 3.20 V | 2.715 V | 2.46 V | pessimistic case is at the 2.44 V brownout threshold |
  | 3.00 V | 2.515 V | 2.26 V | brownout reset in the pessimistic case |

- **Recommended firmware policy:**
  1. Keep BOD at level 7 (2.44 V) or raise it to level 4 (2.84 V). Raising it *trades silent out-of-spec operation for resets*. With level 4, the pessimistic case resets at VBAT ≈ 2.84 + 0.74 ≈ 3.58 V.
  2. Enforce a **software** low-battery policy instead: no Wi-Fi above X dBm, and no motor start concurrent with TX, when VBAT < 3.6 V. Hard deep-sleep at 3.35 V.
  3. Stagger events: start the ERM only outside Wi-Fi connection/scan bursts, and ramp the motor PWM over 20–50 ms to cut inrush.
  4. Compensate the motor duty for VBAT. Today's fixed 72% duty gives 0.72 × 4.2 = 3.02 V average at full charge, but only 0.72 × 3.5 = 2.52 V at low charge. A duty of min(1, 3.0 V / VBAT) keeps vibration constant.
  5. Fit a flyback diode across the ERM and a local bulk capacitor (for example 47–100 µF) at the motor's VBAT tap. Keep motor return current off the ESP32 ground path.
- At low SoC, an unplug transient (section 3) plus a TX burst can reach about 2.3 V on the rail, which is a real brownout-reset path.

### Gaps
- No measured data exists for this board (scope captures of V3V3/VBAT under TX + motor). The ESP32-S3 TX peak current was not verified from the datasheet. Exact brownout-level voltages are "estimates" per Espressif.

---

## 8. Reading battery voltage reliably (GPIO12/ADC2, 66.7 kΩ source, Wi-Fi), SoC mapping, low-battery thresholds

### Takeaway
BAT_ADC = VBAT/3: 1.40 V at 4.2 V and 1.00 V at 3.0 V. The 66.7 kΩ source impedance is fine because the 100 nF capacitor turns it into a stiff, low-pass-filtered node with τ ≈ 6.7 ms.

The main hazards are:
- GPIO12 is on **ADC2**, which Wi-Fi shares. Reads can fail with ESP_ERR_TIMEOUT.
- Resistor tolerance.
- Reading under load.

Read with Wi-Fi idle, take a median of many samples, apply per-unit two-point calibration, and map resting voltage to SoC through a lookup table.

### Cited Findings
- BAT_ADC is IO12, with a 200K/100K divider and 100 nF — [schematic](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-1.47/ESP32-S3-Touch-LCD-1.47-Schematic.pdf)
- ESP-IDF on ESP32-S3:
  - "ADC2 is also used by Wi-Fi".
  - `adc_oneshot_read()` "may fail when the ADC is in use by other drivers/peripherals, and return" `ESP_ERR_TIMEOUT`, in which case "the ADC raw result is invalid".
  - Raw results should be converted with the calibration APIs (`adc_cali_create_scheme_x`).
  - Source: [ESP-IDF ADC oneshot (esp32s3)](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/peripherals/adc/adc_oneshot.html)
- Espressif recommends ADC1 and a 0.1 µF filter capacitor at the pin. Keep the ADC GPIO "at or below 1.4 V or above 2.0 V for the first 5 ms" after CHIP_PU rises — [Espressif HW guidelines](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32s3/schematic-checklist.html)
- Waveshare's demo samples the battery ADC every 1000 ms — [Waveshare wiki](https://www.waveshare.com/wiki/ESP32-S3-Touch-LCD-1.47)
- Li-Po voltage reference points:
  - 4.2 V maximum; "about 3.7V for the majority of the battery life"; 3.4 V "dead"; 3.0 V cutoff — [Adafruit](https://cdn-learn.adafruit.com/downloads/pdf/li-ion-and-lipoly-batteries.pdf)
  - 3.7 V/cell is a nominal label "not a reliable battery %" — [HobbyKing voltage chart blog (search snippet)](https://hobbyking.com/blog/lipo-battery-voltage-chart-per-cell-what-3-7v-4-2v-3-5v-means)
  - Sources disagree on the floor (3.0 V vs 3.2 V vs 3.3 V) — [Core Electronics forum](https://forum.core-electronics.com.au/t/lipo-batteries-max-safe-min-voltages/5537); [Digi-Key forum](https://forum.digikey.com/t/li-ion-lipo-battery-storage-and-permanent-capacity-loss/19946) (from search summaries)

### Inferences
- **Divider math.** V_ADC = VBAT × 100k / 300k:

  | VBAT | V_ADC |
  |---|---|
  | 4.20 V | 1.400 V |
  | 3.70 V | 1.233 V |
  | 3.30 V | 1.100 V |
  | 3.00 V | 1.000 V |

  Thevenin source = 200k ∥ 100k = **66.7 kΩ**. With 100 nF, τ = 6.67 ms, and settling to 12-bit (≈ 8.3τ) takes about 55 ms after a step. That is fine for a battery, but it means TX/motor sag is averaged into readings taken within tens of ms of a burst.
- **Charge-sharing error.** The ADC sample cap is a few pF (assumption) against 100 nF, so the error is < 0.01%. Pin leakage of 50 nA (assumption) × 66.7 kΩ = 3.3 mV at the pin, or 10 mV at VBAT.
- **Tolerance error.** For 1% resistors, the worst-case ratio is 101 / (198 + 101) = 0.3378 vs 0.3333, which is +1.34%, or ±56 mV at 4.2 V. That is about ±10% SoC on the plateau. For 5% parts, the error is about ±6.7%, roughly ±0.28 V. **Per-unit two-point calibration** is therefore needed: measure VBAT with a DMM at two points, for example on USB at 4.2 V and on battery at about 3.6 V. Store gain and offset in NVS, then apply them on top of the ESP-IDF curve-fitting calibration.
- **ADC2 + Wi-Fi.** GPIO12 = ADC2_CH1 on ESP32-S3 (GPIO11–20 = ADC2_CH0–9, per the ESP32-S3 IO MUX table; not re-fetched, verify). Recommended handling:
  1. Read before `esp_wifi_start()` or during known Wi-Fi idle windows.
  2. On `ESP_ERR_TIMEOUT`, retry 3–5 times with 2–5 ms backoff, then keep the last good value.
  3. Take 16–32 samples, use a median or trimmed mean, then apply an EMA (α ≈ 0.1) across 1–10 s.
  4. Avoid sampling within about 50 ms of motor activity or TX bursts (RC τ 6.7 ms ⇒ wait ≥ 8τ).
  5. Use the attenuation that covers 1.0–1.45 V with margin. 12 dB is safe; 6 dB may give better linearity if its range exceeds 1.45 V on the S3 (verify in the S3 datasheet).
- **Startup note.** At full charge V_ADC = 1.400 V, right at Espressif's "≤ 1.4 V or > 2.0 V for the first 5 ms" boundary. With +1.3% tolerance it could be 1.42 V. This is probably benign, since Waveshare ships the design, but it is noted for completeness.
- **IR compensation.** VBAT_rest ≈ VBAT_meas + I_est × R_src. At 0.1 A × 0.25 Ω that is +25 mV, which is small. Readings during TX (0.5 A) would read about 0.13–0.2 V low, so do not use them for SoC.
- **Suggested resting-voltage → SoC lookup table** (approximate typical LiCoO₂/graphite 1S curve at low C-rate and room temperature):
  - Anchors are cited: 4.2 = 100%, about 3.7 V = mid-plateau, 3.4 V ≈ empty (Adafruit).
  - **Intermediate points are my interpolation, not from a fetched table.** Characterize the actual cell with one full constant-load discharge and coulomb count.

  | V_rest | SoC |
  |---|---|
  | 4.20 V | 100% |
  | 4.10 V | ~90% |
  | 4.00 V | ~78% |
  | 3.90 V | ~65% |
  | 3.85 V | ~57% |
  | 3.80 V | ~48% |
  | 3.75 V | ~40% |
  | 3.70 V | ~30% |
  | 3.65 V | ~20% |
  | 3.60 V | ~13% |
  | 3.55 V | ~9% |
  | 3.50 V | ~6% |
  | 3.45 V | ~4% |
  | 3.40 V | ~2% |
  | 3.30 V | 0% (firmware empty) |

- **Firmware thresholds** (resting VBAT, with about 50–100 mV hysteresis):

  | VBAT | Action |
  |---|---|
  | ≥ 4.10 V with rising dV/dt | Probably on USB/charging (the only indirect indicator; STAT is not on a GPIO) |
  | ≤ 3.60 V (≈ 13%) | "Low battery" UI. Reduce Wi-Fi TX power and do not overlap ERM starts with TX. |
  | ≤ 3.50 V (≈ 6%) | "Critical". Disable Wi-Fi (or BLE only), shorten vibration, save state. |
  | ≤ 3.35 V (≈ 1%), or any loaded reading ≤ 3.25 V | Shutdown: deep sleep with wake only by button or a long timer, backlight off, LCD/touch in sleep. |

  This keeps the rail ≥ 3.0 V in the nominal case and stops discharge well above the cell's 3.0 V limit, despite the board's fixed µA drains.
- **USB-charging display.** When on USB, VBAT reads the charger's CV/CC voltage, not the rest voltage. Show a "charging" state rather than a percentage when VBAT > 4.1 V and rising.

### Gaps
- No fetched source gave a full Li-Po OCV-SoC table, so the intermediate LUT points are approximate and labelled as such.
- ESP32-S3 ADC attenuation ranges, curve-fitting support and the GPIO12 = ADC2_CH1 mapping were not re-fetched; verify in the ESP32-S3 datasheet and the ESP-IDF ADC calibration docs.
- The divider resistor tolerance on the board is not stated in the schematic text.
- No ESP32-S3 errata on ADC2 accuracy was checked.
