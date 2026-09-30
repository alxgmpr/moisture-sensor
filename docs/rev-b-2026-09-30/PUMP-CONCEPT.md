# Separate BLE peristaltic-pump controller concept

This is a separate product concept. No motor driver, charger, pump connector or pump firmware has been added to the moisture board.

External DC versus LiPo remains undecided. Resolve pump voltage, startup/stall current, flow at the required head, duty cycle, installation distance and power availability before selecting the supply or motor driver. External DC simplifies long running time but needs connector/transient/reverse-polarity protection. LiPo adds charging, cell protection, undervoltage behavior, safe temperature limits and a meaningful pump-energy budget; a moisture-sensor coin cell is not a pump supply.

Use a separately powered BLE MCU and appropriately rated motor driver, with flyback/transient control, local motor bulk capacitance, current sensing and a clean logic rail. Size from measured startup/stall pulses and the exact pump. Keep motor return current out of sensor/MCU ground paths. A reservoir capacitor cannot compensate for an undersized supply indefinitely.

Control requirements: explicit authenticated command, bounded run time/volume, watchdog-off behavior, boot-off state, stall/dry-run detection where supported, low-supply shutdown, manual stop, and a maximum watering budget independent of radio availability. Losing BLE must not leave a pump running. Do not make a single unqualified moisture reading sufficient to start unlimited watering.

Before capture: choose the exact pump and power source, measure its current/flow, specify tubing and fluid compatibility, define BLE ownership/recovery, and review how it pairs with four-depth moisture data. Its schematic, enclosure and tests should live in a separate implementation, not as optional population on this sensor PCB.
