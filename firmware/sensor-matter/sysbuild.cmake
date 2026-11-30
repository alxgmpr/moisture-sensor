# Same board power gate in MCUboot as the BLE image.
set(mcuboot_EXTRA_ZEPHYR_MODULES "${APP_DIR}/../sensor/boot-guard" CACHE STRING
    "Board-specific MCUboot power gate")
