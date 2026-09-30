# Next revision bill of materials

Generated from the canonical schematic on 2026-09-30. This is a **review BOM, not a purchase or fabrication release**. See the [revision plan](docs/rev-b-2026-09-30/PLAN.md) and [CSV](docs/rev-b-2026-09-30/BOM-review.csv). Historical manufacturing BOMs remain unchanged under `docs/schematic-consolidation-2026-09-09/` and `production/`.

U1 is required but DNP for the assembly stage because it is hand fitted. D11/R39 are genuinely optional status-LED parts. PCB-only features and the CR2032 cell are not purchasing rows. J4 requires the separately purchased **TC2030-CTX-NL** cable; it is a bare-board contact footprint. Availability and total procurement cost are not established for every line.

| Refs | Value | MPN | Manufacturer | LCSC | Qty | DNP |
| --- | --- | --- | --- | --- | --- | --- |
| BT1 | CR2032-BS-6 | CR2032-BS-6 | Lian Xin Technology | C22363833 | 1 |  |
| C3,C21,C23 | 10uF/25V X5R | CL10A106MA8NRNC | Samsung | C96446 | 3 |  |
| C22,C24 | 1nF 50V X7R | 0402B102K500NT | FH | C1523 | 2 |  |
| C25,C26 | 2.2uF/6.3V X5R | CL05A225MQ5NSNC | Samsung | C12530 | 2 |  |
| C27-C29 | 100nF 16V X7R | CL05B104KO5NNNC | Samsung | C1525 | 3 |  |
| D1-D10,D12,D13 | TPD1E01B04DPYR | TPD1E01B04DPYR | Texas Instruments | C779389 | 12 |  |
| D11 | RED DNP | LTST-C190KRKT | Lite-On | C94869 | 1 | DNP |
| L10 | 2.2uH 20% DFE201210U-2R2M=P2 | DFE201210U-2R2M=P2 | Murata | C2049745 | 1 |  |
| Q1 | DMG2305UX-13 | DMG2305UX-13 | Diodes Incorporated | C144153 | 1 |  |
| R22,R23,R30,R31,R36,R37,R42,R43 | 4.7k 1% | 0402WGF4701TCE | UNI-ROYAL | C25900 | 8 |  |
| R32-R35 | 100 1% | 0402WGF1000TCE | UNI-ROYAL | C25076 | 4 |  |
| R38 | 0R | 0603WAF0000T5E | UNI-ROYAL | C21189 | 1 |  |
| R39 | 1kR 1% | 0402WGF1001TCE | UNI-ROYAL | C11702 | 1 | DNP |
| R40,R41 | 100kR 1% | 0402WGF1003TCE | UNI-ROYAL | C25741 | 2 |  |
| SW1 | WAKE / MEASURE | B3U-1000P | Omron | C231329 | 1 |  |
| U1 | 453-00001R BL54L15 | 453-00001R | Ezurio |  | 1 | DNP |
| U2 | nPM2100-QEAA | NPM2100-QEAA-R7 | Nordic Semiconductor | C46968654 | 1 |  |
| U3 | FDC1004 | FDC1004DGSR | Texas Instruments | C2865994 | 1 |  |
| U4 | SHT40-AD1B | SHT40-AD1B-R2 | Sensirion | C2909890 | 1 |  |
| U5 | VEML7700-TR | VEML7700-TR | Vishay | C504893 | 1 |  |
| X1 | CM8V-T1A 32.768kHz CL=7pF 20ppm | CM8V-T1A-32.768KHZ-7PF-20PPM-TA-QC | Micro Crystal | C5136974 | 1 |  |
