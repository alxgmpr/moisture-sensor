# Next hardware revision — engineering record

This is an experimental, reviewable native design, **not a fabrication release**. `PLAN.md` records the baseline and decisions. The root KiCad project is authoritative; `production/`, historical manufacturing source, and firmware binaries have not been regenerated or flashed. “NEXT” avoids reusing the inconsistent historical schematic Rev C / PCB Rev A identifiers.

## Implemented electrical changes

- J4 uses the Tag-Connect TC2030 contact geometry. The required cable is **TC2030-CTX-NL**, not an arbitrary cable with the same contact shape. Pad mapping: 1 = +3V3 VTref, 2 = SWDIO, 3 = reset, 4 = SWCLK, 5 = GND, 6 = SWO. Existing series protection/clamps remain. The source drawing is [Tag-Connect TC2030-CTX](https://www.tag-connect.com/wp-content/uploads/bsk-pdf-manager/TC2030-CTX_1.pdf). Check cable orientation, probe approach and retention clip on the assembled open enclosure. VTref is a reference input, not permission to power the target from a debugger.
- R38 is a removable 0603 0-ohm link in the **only BT1-positive path**, `/VBAT_CELL` to `/VBAT_RAW`. D1, Q1, protected VBAT capacitance and all loads are downstream. TP18 is cell-side; TP9 is load-side. With a current meter in place of R38, avoid a debugger or fixture providing another power path. A continuity test with the link removed remains mandatory.
- D11 and R39 are optional DNP red LED / 1k resistor. P1.08 drives the LED high; R40 = 100k pulls it low during reset/high impedance. Firmware must explicitly turn it off before sampling lux and before sleep. This is a status indicator, not a permanent power LED.
- SW1 is B3U-1000P, grounded contact on P1.09 with R41 = 100k pull-up. It supports MCU System ON and System OFF GPIO wake while the PMIC remains running. It cannot revive an unpowered MCU in PMIC ship/hibernate. No 3.3V GPIO has been tied to SHPHLD. Existing battery-removal startup remains available.
- U5 is **VEML7700-TR**, side view, with C29 = 100nF. Its optical face is board -Y (toward the antenna end), and its modeled optical center is 1.95 mm above the board. The custom footprint follows Vishay's four-pad TR drawing; TT is not an interchangeable optical orientation. Main-bus address is 0x10. It remains powered from +3V3 and uses software shutdown, avoiding a new unpowered I²C endpoint. The STEP file is an envelope model, not a detailed vendor model. See [Vishay datasheet](https://www.vishay.com/docs/84286/veml7700.pdf).
- All four FDC1004 channels now have 4.7k input resistors and TPD1E01B04 clamps on the protected side. New parts are R42/R43, D12/D13 and TP21/TP22. U3 and its local bypass pair moved 5 mm toward the dry head and 6 mm sideways. The four input fanouts are separated from the PMIC switch node. SHLD1 drives the common guard; SHLD2 is now NC. Firmware must use four single-ended measurements, not differential modes that need separate shield signals. [TI FDC1004 Rev C](https://www.ti.com/lit/ds/symlink/fdc1004.pdf) describes this mode and its shield behavior.
- Module alignment and pin-1 marks are silkscreen only. The upper alignment marks are inset because the antenna end is flush with the PCB edge. No alignment copper was added. The old copper layer-stack artwork was removed; it conflicted with TH2 and was not electrical circuitry.

## Probe geometry and evidence boundary

The old active-band span was **67 mm**, from y=122 to y=189. The new span is **117 mm**, y=142 to y=259: the requested additional 50 mm. Four 15 × 27 mm rectangles occupy all four copper layers, each tied to its own channel. Same-net buried copies do not multiply the soil-facing area by four. Individual band area is now 405 mm² versus 480 mm²; prior calibration is invalid.

| Channel | Global PCB Y | Depth below maximum soil line |
|---|---|---|
| CIN1 / SENSE1 | 142–169 mm | 3–30 mm |
| CIN2 / SENSE2 | 172–199 mm | 33–60 mm |
| CIN3 / SENSE3 | 202–229 mm | 63–90 mm |
| CIN4 / SENSE4 | 232–259 mm | 93–120 mm |

The maximum soil line is y=139; the tip is y=265, giving **126 mm maximum insertion**. The retained head exits at y=114, leaving **25 mm dry clearance**, independent of sensing depth. Overall length is 225 mm versus 155 mm. The extra 70 mm consists of 50 mm active span and 20 mm extra dry clearance. These are design dimensions, not measured useful sensing depth. The obsolete soil line at y=155 assumed an air-reference pad and is not a valid baseline for this four-soil-channel revision.

The latest [SENSE2 investigation](../sense2-investigation-2026-09-25.md), including confirmed hand grip/release, was read before changing geometry. It does not establish a cause for weak soil response. This revision is an experiment, not a claimed fix. Each band needs the same controlled-target and packed-soil tests, order swapping, individual CAPDAC/raw logging, and dry/wet/temperature calibration after coating. Longer feed lengths, adjacent bands and coating may change coupling. Keep a baseline-size coupon so these effects can be separated.

## Power domains and sleep

Native netlist checks confirm R22/R23 = 4.7k to +3V3 on main SDA/SCL; R36/R37 = 4.7k to +3V3_FDC_SW on FDC SDA/SCL. They were not missing and were not duplicated. Main endpoints are U1, nPM2100, bare SHT40 and VEML7700. The FDC bus is dedicated and gated. Existing firmware suspends the FDC bus and disables pin bias before removing its rail; audit the same sequence in the four-channel implementation. Never leave an MCU output high against the switched-off FDC.

At 100kHz, the simple RC rise-time bound with 4.7k and 1µs is Cbus < 251pF (0.8473 RC). This is a calculation, not a measured bus capacitance or rise time. Measure both buses with the fixture attached and detached. Verify the FDC rail remains near zero with main power on, including temperature and cable leakage cases.

No speculative reservoir capacitor was added. A candidate belongs on **protected VBAT after R38**, near the PMIC input, so it is included in current measurements. Determine value from measured pulse deficit, C ≥ I·dt/ΔV, plus ESR, DC bias, leakage and inrush limits. An illustrative 10mA, 3ms, 0.2V deficit would require 150µF if the capacitor alone supplied it; this is not a selected value or a board measurement. Preserve current 10µF/25V 0603 C21/C23 and characterize cold/aged CR2032 behavior first.

Retain FDC1004 for this initial revision. Its shield support and existing diagnostic firmware are useful controls. At 3.3V and 750µA typical active current, four ideal 10ms conversions imply about 99µJ of converter energy, excluding startup, retries, offsets, MCU, I²C and boost losses. Actual energy per valid four-band result must be measured across R38. A replacement comparison must include soil response, shield loading, repeatability and firmware complexity, not just nominal standby current.

## Firmware work required before this PCB is usable

Current firmware remains the known-good **two-channel** implementation; it is not represented as supporting this revision. Add a revision-specific board configuration, four raw channels and four calibration records with a versioned migration. Do not silently reuse two-zone calibration or device identity. Measure invalid/saturated channels explicitly instead of reporting plausible moisture.

Button behavior target: debounce; short press wakes and measures immediately; a deliberate held press opens a bounded BLE configuration/OTA window. Keep a fixed maximum session timeout even if a client stalls. Disable GPIO SENSE while servicing a press and re-arm only after release so a held button cannot reboot-loop. Verify P1.09 wake on the exact silicon revision; Nordic erratum 114 requires attention to LDETECT in System ON. Sleep must turn off LED, shut down lux, suspend both buses as appropriate and then configure wake.

Lux processing must use [Vishay AN 84323, 6 March 2025](https://www.vishay.com/docs/84323/designingveml7700.pdf), including its current resolution table (gain 1, 100ms: 0.0672 lx/count). Start at low gain, check saturation, wait a complete new integration after range changes, and apply the manufacturer's high-light polynomial for the supported gain/range conditions. The document has differing 100lx/1000lx wording; validate the transition against the worked 1500→1658lx example and a reference meter rather than importing an older library's constants unquestioned. Calibrate window attenuation separately. Keep LED off during integration and add an opaque optical divider.

BTHome illuminance is object 0x05, unsigned 24-bit little-endian in 0.01lx units, per the [BTHome specification](https://bthome.io/format/). Four moisture objects plus lux may exceed the existing legacy advertising payload budget with the other sensors. Calculate the complete packet and test the receiver's repeated-object ordering; use an explicitly versioned/rotating payload strategy if necessary. Do not truncate a fourth channel or assume Home Assistant entity naming without an integration test.
