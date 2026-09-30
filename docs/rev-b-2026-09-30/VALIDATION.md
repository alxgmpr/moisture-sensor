# Electrical candidate validation — 2026-09-30

This is a checked **electrical/probe checkpoint**, not a completed mechanical revision or fabrication release. The enclosure-size question is pending. Compact-head placement, SHT recess/vent, enclosure retention, window/seal and mounting-hole removal remain implementation work. Current firmware still supports two channels.

## Native build checks

KiCad CLI: `10.99.0-4413-g83b5faf3d5`. Root project files remain authoritative. Input hashes are in [checks/design-sha256.txt](checks/design-sha256.txt).

| Check | Pre-edit baseline | This checkpoint |
|---|---|---|
| ERC | 0 errors, 11 warnings | **0 errors, 10 warnings** |
| Refilled DRC | 3 errors, 55 warnings | **0 errors, 35 warnings** |
| Unconnected PCB items | 0 | **0** |
| Schematic/PCB parity findings | 0 | **0** |
| Revision-specific netlist checks | Not applicable | **Pass** |
| Firmware/production artifact hashes | Recovery archive | **1,930 files identical, 0 mismatches** |

The three baseline DRC errors were resolved by relocating the two +3V3 vias outside the existing no-via power-pour keepout and removing the decorative copper layer-stack marker that conflicted with TH2. No DRC rule was relaxed. Duplicate/dangling SDA vias and silkscreen clipping introduced during routing were corrected before this checkpoint.

The remaining **35 DRC warnings are all library-footprint mismatches**: C26, C28, C29, D2, D3, D4, R30, R31, R36, R37, R38, TP1, TP10, TP11, TP12, TP13, TP14, TP15, TP16, TP17, TP18, TP19, TP2, TP20, TP21, TP22, TP3, TP4, TP5, TP6, TP7, TP8, TP9, U2, U4; see the exact references/UUIDs in [drc-final.json](checks/drc-final.json). The board retains project-specific pad/model/silkscreen edits, including intentionally removed test-pad rings and crowded passive outlines. These warnings remain visible; a zero-error result is not a blanket approval of every library difference. Do not refresh footprints indiscriminately, especially the established U2/U4 package corrections.

The **10 ERC warnings are C_Small library-symbol mismatches** on C3 and C21–C29. The two baseline connected-NC warnings are gone. The exact native report is [erc-final.json](checks/erc-final.json). Pin connectivity is independently checked by the exported netlist and PCB parity; library warnings remain for review.

`python3 scripts/rev_b/check_netlist.py output/rev-b-2026-09-30/revision.xml` checks the cell-positive cut at R38, six-contact cable mapping, four protected inputs, single-ended shield connection, both pull-up rails, lux pins, LED pulldown, button and exact SHT ordering code. It proves declared connectivity only. Removed-link continuity, powered-off leakage and firmware pin sequencing still require hardware/firmware tests.

## Visual and 3D review

Reviewed the complete schematic plus enlarged protection/addition sections, front and mirrored-back copper/silkscreen, the long probe and a top 3D rendering. Corrected new label overlaps, protection-block boundaries, stale air-reference markings, tiny/clipped fixture text and overlapping silk rings. The four electrode bands and dry-neck/soil markings are visible in the review outputs.

Review outputs are isolated under `output/rev-b-2026-09-30/`: `front-final.svg`, `back-final.svg`, `schematic-final/`, `review-3d-handfit.png` and `review.step`. Native STEP export completed after replacing the missing D12/D13 system model references with the existing project-local TI model. VEML7700 uses an explicitly approximate package envelope. No final case is included, so these views do **not** demonstrate sealed-enclosure fit or interference clearance.

The render-only board copy removes U1's assembly-stage DNP and position-file exclusion flags solely to show the hand-fitted module. Its model paths are expanded for rendering. The canonical board and schematic retain those assembly flags. This generated copy is not a design authority and must never be used for manufacturing or back-annotation.

## Reproduce checks

Run from the repository root with the installed KiCad CLI:

```sh
kicad-cli sch erc --format json -o output/rev-b-2026-09-30/erc-final.json nrf-moisture-sensor.kicad_sch
kicad-cli pcb drc --refill-zones --schematic-parity --format json -o output/rev-b-2026-09-30/drc-final.json nrf-moisture-sensor.kicad_pcb
kicad-cli sch export netlist --format kicadxml -o output/rev-b-2026-09-30/revision.xml nrf-moisture-sensor.kicad_sch
python3 scripts/rev_b/check_netlist.py output/rev-b-2026-09-30/revision.xml
```

On this host the CLI is `/Applications/KiCad/KiCad.app/Contents/MacOS/kicad-cli`. The checkpoint reports apply to the hashed inputs, not later edits.

## Evidence limits

No board was ordered, no device was flashed, and no new physical measurements were made. Soil response, shielding load/coupling, coating durability, current/energy, GPIO wake, lux compensation/window behavior, humidity vent response, RF performance and rain/splash sealing remain unqualified. Calculated rise-time, energy and coating dimensions in the engineering/process records are expectations, not measurements. See [mechanical/process qualification](MECHANICAL-AND-QUALIFICATION.md) for the test sequence and [PLAN.md](PLAN.md) for remaining implementation work.
