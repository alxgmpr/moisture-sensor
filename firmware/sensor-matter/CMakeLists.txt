cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(board_sensor_matter)

include(${ZEPHYR_CONNECTEDHOMEIP_MODULE_DIR}/config/nrfconnect/app/enable-gnu-std.cmake)
# Nordic's shared Matter sample code, minus its board/LED/button layer: this
# board has no LEDs or buttons, and that layer does not compile without them.
set(COMMON ${ZEPHYR_NRF_MODULE_DIR}/samples/matter/common/src)
target_include_directories(app PRIVATE ${COMMON})
target_sources(app PRIVATE
  ${COMMON}/app/task_executor.cpp
  ${COMMON}/app/matter_init.cpp
  ${COMMON}/app/matter_event_handler.cpp
  ${COMMON}/watchdog/watchdog.cpp
  ${COMMON}/event_triggers/event_triggers.cpp
  ${COMMON}/event_triggers/default_event_triggers.cpp
)
include(${ZEPHYR_NRF_MODULE_DIR}/samples/matter/common/cmake/data_model.cmake)
include(${ZEPHYR_NRF_MODULE_DIR}/samples/matter/common/cmake/zap_helpers.cmake)
ncs_get_zap_parent_dir(ZAP_PARENT_DIR)

target_include_directories(app PRIVATE src ../sensor/src ${ZAP_PARENT_DIR})
# sensor.c is the same PMIC/FDC/SHT driver the BLE image and MCUboot guard use.
target_sources(app PRIVATE src/main.cpp src/ota.cpp src/soil.cpp src/board_power.c
  ../sensor/src/sensor.c ../sensor/src/config.c)
ncs_configure_data_model()
