# Mechanical decisions, process and qualification

## Enclosure and retention — still an outline gate

Exposure is **outdoor rain and splash**, per the user; the electronics enclosure is not specified for immersion. The probe itself will experience prolonged damp soil, so this does not waive coating/edge qualification.

The compact target is **Hammond 1551WHGY** (60 × 35 × 22 mm). Its [manufacturer drawing](https://www.hammfg.com/files/parts/pdf/1551WHGY.pdf), revision 31 August 2023, specifies a maximum PCB of 54.5 × 29.5 mm and 17.3 mm internal height. The current native head is still 74 × 34 mm, with an additional SHT jut. **It does not fit this enclosure.** Rotating the CR2032 holder can put its 30.6mm pad span along the longer dimension, but the module, holder, PMIC, optical path and four-channel analog cluster still need a complete placement fit. This is a selected compact target, not a completed fit or a frozen outline.

The previous 1551WK (80 × 40 × 22 mm) remains a reference fit for the retained head only. Do not order the compact case on the assumption that this PCB drops in. The current 25mm dry neck is measured from the old PCB head exit; final external-case clearance must include wall position and seal/stop tolerances.

Proposed retention is a removable insulating cradle capturing the dry head edges and supporting both probe shoulders. The lid closes onto compression stops, not onto components or the coin cell. Battery replacement must be possible without breaking the probe seal or pulling the PCB against pogo pads. Prototype insertion/bending loads before removing the **four old Ø2.6mm mounting holes**. Those holes remain in the candidate because retention has not yet been established. TH1–TH3 are separate tooling holes, not obsolete enclosure mounting holes.

| Probe penetration | Advantage | Design requirement |
|---|---|---|
| Continuous machined slot in the lower wall, preferred first prototype | Does not interrupt the lid perimeter gasket; battery service need not disturb the probe seal | Replaceable molded/slit grommet, controlled compression, assembly access for the long probe, and no seal load on SHT/optics |
| Paired gasketed notches at the enclosure split | Board can be placed without threading through a slot | Two notch seals must join the lid seal without a capillary leak at either corner; compression stops and repeatable reassembly are essential |

A bare close-fitting slot is not a rain seal. For a 1.6mm PCB with ±10% thickness and 25–50µm coating per face, the calculated coated thickness range is **1.49–1.86mm**, before local edge buildup. Use measured coated coupons to size the gasket, not nominal PCB thickness. Start the machining study with a 2.2mm clearance opening and replaceable elastomer, then determine actual compressed geometry from the chosen seal supplier. For the 20mm probe width, include routed-width tolerance and edge coating on both sides. These are prototype dimensions, not released machining tolerances.

A split nonconductive insertion collar is proposed at the maximum soil line, bearing against both faces over a broad area; do not add an exposed copper stop or a stress-concentrating hole in the probe. Provide a downward drip edge between soil and enclosure. Any drain opening belongs outside the sealed electronics volume, in the splash hood or external recess; an open drain into the PCB cavity defeats the seal.

## SHT40 and lux packaging

The native schematic and purchasing BOM specify **SHT40-AD1B-R2**, the bare variant. Prior statements that the installed part has an AD1F integrated membrane are stale. Do not infer membrane protection from the SHT4x package name. Keep the bare part unless an exact alternate suffix is deliberately approved and the BOM changes with it.

The intended SHT arrangement is a recessed, downward-facing ventilated pocket behind a separate hydrophobic vent, with a splash labyrinth and a route for external droplets to drain. Retain the thermal-isolation neck/slots, minimize copper heat paths, and keep it away from PMIC/LED heating. Do not coat, pot or seal the sensor opening. The current protruding SHT jut has **not yet been redesigned into that recess**; vent part, recess, wall thickness and response time depend on the compact-head fit. Consult [Sensirion's current handling instructions](https://sensirion.com/resource/user_guide/sht/handling_instructions), especially coating masks and contamination/outgassing.

VEML7700-TR faces upward along PCB -Y. The current optical axis was shifted away from the old corner-post centerline. A sealed transparent window must be bonded or gasketed to the enclosure, with an opaque divider isolating the status LED and no battery/fastener/boss in the optical path. A CAD envelope confirms package orientation only. Window transmission, angular response, condensation, UV weathering, spectral error and the long internal optical path are still unqualified. Avoid metalized windows and metal fasteners in the antenna region. Measure the assembled window, not just an uncovered sensor.

## Experimental coating process

Candidate face coating: **MG Chemicals 422B**, evaluated as a process experiment rather than an immersion-qualified soil barrier. Use the current manufacturer's [application guide](https://mgchemicals.com/downloads/application-guides/Application%20Guide-Conformal%20Coatings.pdf) and [product documentation](https://mgchemicals.com/products/conformal-coatings/silicone-conformal-coatings/silicone-modified-conformal-coating/). Its listed room-temperature cure is 48 hours; tack-free is not fully cured. Do not substitute a different formulation under the same process record.

1. Inspect, clean with a coating/sensor-compatible process, dry, and record pre-coat capacitance and insulation readings. Do not immerse the populated SHT in cleaning solvent.
2. Mask SHT opening/vent, lux optical face, module antenna region pending RF qualification, SW1 actuator, battery contacts, R38 rework lands, SWD contacts and fixture pads. Fixture and measurement contacts remain dry inside the enclosure. Mask only the required contact areas; no wet electrode is exposed.
3. Apply controlled face coats to target **25–50µm dry thickness per face**. Seal routed FR-4 edges and the tip with additional passes of the same candidate, targeting approximately 100µm dry edge film. These thicknesses are engineering trial targets, not manufacturer guarantees. Use witness coupons and cross sections or a suitable gauge; do not infer dry thickness from spray time.
4. Cure at controlled room temperature for at least the documented full cure after the final coat, with ventilation and no battery installed. Record temperature, humidity, lot, elapsed time and witness-coupon condition. Avoid an improvised hot bake with an unmasked humidity sensor or battery. Reject voids, sharp exposed fibers, bridges into masks and tacky film.
5. Add a replaceable nonconductive sacrificial tip/edge protector to resist abrasion without covering the active faces unpredictably. Its exact material and retention remain a coupon test. Conformal coating alone is not accepted as proven long-term protection against wet-soil abrasion or water uptake.
6. Calibrate **after full cure and final protective hardware**, using each individual band. Recheck after conditioning and soak. Any coating thickness, resin, geometry or protector change invalidates the calibration transfer assumption.

Coupons should compare the original 16 × 30mm geometry, the new 15 × 27mm band, bare soldermask control, face coating, edge sealing and mechanical tip protection. Keep substrate, layer stack, feed length and soil packing controlled where possible. Test dry air, an identical grounded target at fixed spacing, controlled dry/wet soil, re-drying, 24h/7d/30d damp exposure and repeated insertion. Log raw capacitance, CAPDAC, temperature, leakage and drift; do not calibrate a hand-grip signal into soil moisture.

## Factory and qualification plan

The rear fixture grid has two ground contacts plus protected battery voltage, +3V3, +3V3_FDC_SW, reset, main SDA/SCL and FDC SDA/SCL. `fixture-map.csv` provides absolute coordinates viewed in the board coordinate system; back-view plots are mirrored. Use a keyed fixture and board support close to the probe shoulder. Access the front TC2030 and current-link pads separately. Pogo compression must not bend the long probe or press the cell.

Factory sequence (future hardware work; not performed here):

1. Optical inspection of orientation, solder joints, unpopulated options, coatings/masks and probe edges. Confirm bare SHT suffix and TR lux orientation against receiving labels.
2. With power absent, check polarity and shorts. Remove R38 and prove isolation from cell positive to all downstream supply loads, including D1 leakage paths. Install the meter or restore the specified link.
3. Current-limited power with no installed cell; verify protected VBAT, 3.3V and gated FDC rail. Check both I²C bus idle levels and rise time; verify device IDs/addresses and rail-off leakage.
4. Verify SWD attach and under-reset recovery with the exact cable. Firmware programming/signing is a separately authorized factory step; this task does not flash devices.
5. Exercise all four channels with a repeatable capacitance/target fixture, then coated soil coupons. Check saturation, channel isolation, channel order and readout validity. Test lux in darkness and controlled light through the final window, with LED on/off isolation checks; test SHT response through its vent.
6. Test button wake from MCU System ON and System OFF, held-button behavior, bounded BLE/OTA session timeout, LED-off sleep and firmware rollback. PMIC ship/hibernate wake is not promised by this button circuit.
7. Measure complete-board sleep and pulse current through R38 across supply, temperature and battery ESR corners. Compare energy per **valid four-channel result**, including retries and radio delivery.
8. Assign a unique serial and QR (`ms:NEXT:<serial>`) in the dry-neck label area. Record PCB revision, firmware hash, module/MCU identifier, component/coating lots, calibration, current results and fixture version. The silkscreen rectangle is an ID placement area, not a fabricated unique QR or a completed programming step.

RF tests must use the final cell, enclosure, window, vent, coating and retention parts. Check dry and saturated soil at maximum insertion, wet exterior, several rotations, hand proximity and the intended gateway locations. Record RSSI, packet delivery/retry behavior and configuration/OTA reliability; compare antenna detuning with a baseline board. A DRC pass and a module certification are not final-enclosure RF qualification. Rain/splash, thermal cycling, condensation, corrosion, seal reassembly and insertion-force tests remain required before release.
