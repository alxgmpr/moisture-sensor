# Revision review utilities

The root KiCad schematic and PCB are authoritative. These are not full-board generators.

- `check_netlist.py` reads a native XML export and checks the revision's critical connections. Uses Python's standard library; makes no design edits.
- `native_board.py` selects this exact board from open KiCad IPC sockets, avoiding other open projects. Requires `kicad-python`/KiPy.
- `veml7700_footprint.py` generates only the project-local VEML7700-TR footprint using official KiCad Library Tools' KicadModTree. Run from repository root only when deliberately updating that footprint; review the manufacturer drawing and update the native board separately.

One-time editing migrations were archived in the external recovery directory under `applied-migration-scripts/`. They record development, are not idempotent, and must not be rerun against the current native design. Validation commands and evidence limits are in `docs/rev-b-2026-09-30/VALIDATION.md`.
