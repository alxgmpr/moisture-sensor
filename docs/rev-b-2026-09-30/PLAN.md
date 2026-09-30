# Revision B working plan — 2026-09-30

Status: routed electrical/probe candidate implemented and checked; enclosure size decision pending; NOT a fabrication release.

## Authority and recovery

The requested old directory was renamed. Work is in `/Users/alex/moisture-sensor`, remote `alxgmpr/moisture-sensor`. Root `nrf-moisture-sensor.kicad_pro`, `.kicad_sch`, `.kicad_pcb`, `.kicad_dru` and referenced `lib/` files are canonical. Never regenerate them with retired full-design generators. No on-disk AGENTS.md was found in this checkout or at `/Users/alex/AGENTS.md`; follow the user's supplied instructions, including gh-only GitHub access.

Base commit: `cec331a`; baseline ref `baseline/pre-revision-2026-09-30`; working branch `hardware/rev-b-2026-09-30`. External recovery directory: `/Users/alex/moisture-sensor-revision-backups/2026-09-30/`. Its gzip-verified working-tree archive includes ignored production and firmware files; `user-changes.patch` and `status-before.txt` preserve pre-existing output-file deletions. The baseline branch retains committed history. Do not stage those deletions or rewrite production/firmware artifacts.

## Baseline facts, not design intent

- KiCad 10.99.0: ERC 0 errors / 11 warnings; refilled DRC 3 errors / 55 warnings, 0 unconnected, 0 schematic parity issues. Reports are in the external recovery directory's `checks/`.
- DRC errors: two +3V3 vias in the long power-pour no-via keepout at (74.35,83.64), (74.475,72.675), and TH2 in the layer-marker keepout. Do not weaken keepouts merely to pass.
- U1 = BL54L15 453-00001R; U3 = FDC1004DGSR; U4 = bare SHT40-AD1B-R2. Older AD1F/membrane claims are superseded by the native schematic and BOM.
- Main I2C R22/R23 = 4.7k to +3V3; dedicated FDC R36/R37 = 4.7k to +3V3_FDC_SW. Main U1.28/.35; FDC U1.22/.23. Pull-ups already exist; verify sleep pin configuration as well as rail topology.
- C21/C23 are now 10uF/25V 0603 CL10A106MA8NRNC, not historical 22uF 0402. Current R30/R31 are 4.7k, versus 5.1k in September 9 manufacturing source. Do not overwrite the manufacturing source.
- Latest checked-in SENSE2 investigation includes the subsequent strong hand-grip/release response. Soil-specific cause remains unresolved in that record. No cause is established, and no new physical measurements are made in this revision task.

## Confirmed requirements

Keep FDC1004; use all four inputs per the subsequent user request. The original two channels remain soil sensors. Add VEML7700 (exact side-view suffix TR, not TT). Add silk-only module alignment/pin 1; six-contact SWD with reset and VTref; whole-board removable battery link; optional GPIO LED; wake/measure/bounded OTA button; rear fixture pads; protected ventilated SHT; insertion/depth identification; coating and factory/RF qualification procedures. Keep pump controller as a separate concept, with DC versus LiPo unresolved. Do not order or flash.

## Implementation choices to verify

| Work | Proposed implementation | Dependency / acceptance |
|---|---|---|
| Module | Retain BL54L15 for this electrical candidate; investigate exact BL54L10 453-00225 ordering code and alternate module families | Stock, total landed/assembly cost, matching land pattern, firmware fit; no SoC-only substitution |
| SWD | TC2030-CTX-NL six-contact mapping, retaining existing protection | Verify manufacturer's cable drawing, pad 1, retention clip and open-case access |
| Battery measurement | 0R in sole BT1 positive path before protection leakage/capacitance; pads on both sides | Remove link and prove no source-to-load conductive bypass; debugger must reference only |
| LED | Active-high GPIO, series resistor, optional DNP; low before sleep | MCU reset/default high-Z plus low-side resistor path prevents autonomous illumination |
| Button | Grounded GPIO sense input for System ON/OFF; select wake-capable port | Current firmware keeps PMIC on. Ship/hibernate wake requires separate PMIC-compatible contact, never tie SHPHLD to 3.3V |
| Lux | VEML7700-TR on always-on main bus, local 100nF, software shutdown | Upward optical face, window transmission, radio keepout, opaque separation from LED; avoid powered-off bus path |
| SHT | Keep exact bare AD1B part and document separate protected vent, or deliberately change exact part | No claim of membrane protection without actual membrane part; recess requires enclosure geometry |
| Fixture | Rear pads for ground, battery, rails, reset, main/FDC buses | Probe clearance, board support, no exposed wet-area test pads |
| Longer probe | Add 50 mm to sensing depth; dimension dry neck separately; four depth bands confirmed | Preserve original SENSE2 evidence; qualify new geometry with soil and coating coupons |
| Enclosure | Smaller candidate with mechanical retention and serviceable cell; compare continuous slot to split gasket | Outdoor rain/splash confirmed; battery/antenna/optics/vent packaging and sealing tolerance |
| FDC relocation | Move FDC/protection/analog pads as one dry-side cluster | Final enclosure/soil line; preserve short protected nodes and driven shielding |
| Mounting holes | Remove only after retention is defined | Existing small TH footprints are manufacturing tooling holes, not automatically obsolete mounting holes |
| Reservoir capacitor | No speculative extra VOUT bulk | Measure cell pulse droop, compute required charge/ESR/leakage and check PMIC inrush/stability first |

## Unresolved consequential choices and work gates

User confirmed another 50 mm of sensing depth, dry clearance sufficient for a Hammond-style enclosure, and outdoor rain/splash (not immersion). User subsequently requested all four FDC inputs. User confirmed all four channels are separate soil-depth bands; no air-reference channel. Independent electrical work continues. Probe geometry, enclosure outline, insertion stop, hole removal and final sensor/optics placement cannot be frozen from current evidence. SENSE2 matched-target/soil-packing experiments are physical qualification gates, not something a clean DRC resolves.

## Validation and deliverables

Keep native schematic/PCB authoritative and matched. Export netlist/BOM from schematic. Run ERC, refilled DRC with schematic parity, inspect schematic sections and front/back/3D renders, and compare violations to baseline. Capture calculated versus tested claims explicitly. Keep generated review output separate from known-good production. Deliver implementation record, module/enclosure decision evidence, coating/coupon protocol, factory test and final-enclosure/wet-soil RF plan. No fabrication release while geometry or qualification gates remain.

## Review checkpoint

[Engineering implementation](ENGINEERING.md), [BOM](BOM-review.csv), [validation](VALIDATION.md), [module comparison](MODULES.md), [mechanical/process qualification](MECHANICAL-AND-QUALIFICATION.md), and [separate pump concept](PUMP-CONCEPT.md) are the current records.

| Requested work | Current result | Remaining gate |
|---|---|---|
| 1. Module marks | Native silk corner marks and pin 1 | Assembly observation |
| 2. Six-pin SWD | TC2030-CTX-NL pinout, VTref/reset, protection and routing | Cable/clip approach and recovery test |
| 3. Longer probe | Four bands; active span +50mm, independent 25mm dry neck | Final case wall location and useful soil depth measurement |
| 4. Current link | R38 and accessible front TP18/TP9; sole cell-positive path checked | Removed-link isolation and actual current measurements |
| 5. LED | GPIO, series resistor and reset pulldown; LED/resistor DNP | Firmware sleep and optical isolation tests |
| 6. Button | P1.09 grounded switch; MCU ON/OFF wake circuit | Debounce/window firmware; no PMIC-off wake claim |
| 7. SHT protection | Bare AD1B suffix reconciled; vent/recess requirements documented | Enclosure-dependent recess and exact vent implementation outstanding |
| 8. Fixture pads | Ten-pad rear group, CSV coordinates and labels | Fixture mechanics and test execution |
| 9. Mounting holes | Four old holes retained deliberately | Establish enclosure retention before removal |
| 10. I2C domains | Existing 4.7k pull-ups verified; lux on always-on bus | Measured rise time and switched-off leakage |
| 11–12. Radio/module alternatives | Exact L10 shared footprint documented; L05/other modules assessed; L15 retained | Fresh L10 firmware/OTA build and total-cost quotation before substitution |
| 13. Depth labels | Four depth ranges and maximum soil line, outside active bands | Coating readability and final wall/stop dimensions |
| 14. Dry analog placement | FDC, protection and sense/shield pads moved up; four channels routed | Final compact-head layout if selected; shielding/soil measurements |
| 15. Coating | Trial process, masks, edge/tip protection and post-cure calibration specified | Coupon validation; not a proven wet-soil barrier |
| 16. Enclosure | 1551WH compact target compared with retained-head 1551WK | User size choice pending; CAD retention/seal and outline freeze outstanding |
| 17. VEML7700 | Exact TR side-view footprint, model envelope, circuit/routing and firmware plan | Enclosure optical window/divider; firmware and reference-light tests |
| 18. Pump | Separate BLE-controller concept documented | DC versus LiPo undecided; no sensor-board implementation |
| Additional | Four soil bands confirmed; FDC retained; coupon, stop, serial/QR, factory and RF plans | Physical experiments; unique IDs assigned only during production |

The enclosure question is consequential: 1551WH is 60×35×22mm and requires a complete head relayout; 1551WK is 80×40×22mm and can accommodate the retained head envelope, with sensor-pocket/seal changes. Neither is an approved completed mechanical assembly. No smaller-case fit is implied by the electrical checks.
