# This component is intentionally not selected by the integrated project.
# A future, separately approved CORE configuration selects it after generated
# target evidence proves the effective dependency graph and forced guard.

idf_component_register(
  # The shared timing implementation is non-inline and the integrated main
  # component is intentionally absent from Core. Keep this as the sole Core
  # registration of systemTime(); do not duplicate it in a new Core source.
  SRCS core_runtime_esp32.cpp ../src/system_time.cpp
  INCLUDE_DIRS ../include
  REQUIRES
    arduino
    app_update
    esp_http_server
    esp_wifi
    esp_event
    esp_netif
    esp_timer
    esp_partition
    esp_app_format
    esp_driver_gpio
    esp_driver_i2c
    esp_driver_spi
    fatfs
    freertos
    mbedtls
    mdns
    nvs_flash
    sdmmc
    spi_flash)

# This is source-level wiring only.  A future configure gate must inspect the
# generated command database and Ninja rules before treating it as proven.
option(PP_CORE_ENGINEERING_SIMULATION "Enable the protected Core engineering input profile" OFF)
if(PP_CORE_ENGINEERING_SIMULATION)
  target_compile_definitions(${COMPONENT_LIB} PRIVATE PP_CORE_ENGINEERING_SIMULATION=1)
  target_link_libraries(${COMPONENT_LIB} PRIVATE idf::esp_driver_usb_serial_jtag)
else()
  target_compile_definitions(${COMPONENT_LIB} PRIVATE PP_S4_PRODUCTION_CORE=1)
endif()
option(PP_CORE_ENGINEERING_OTA "Enable signed OTA on the isolated Core engineering profile" OFF)
option(PP_CORE_RACING_DEMO "Simulated Rally and Drag Core demonstration" OFF)
if(PP_CORE_RACING_DEMO)
  if(NOT PP_CORE_ENGINEERING_SIMULATION OR PP_CORE_ENGINEERING_OTA)
    message(FATAL_ERROR "Racing demo requires simulation without OTA")
  endif()
  target_compile_definitions(${COMPONENT_LIB} PRIVATE PP_TIMED_STAGE_ENGINEERING=1 PP_DRAG_ENGINEERING=1)
endif()
if(PP_CORE_ENGINEERING_OTA)
  if(NOT PP_CORE_ENGINEERING_SIMULATION OR NOT CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE)
    message(FATAL_ERROR "Core engineering OTA requires the engineering profile and bootloader rollback")
  endif()
  string(LENGTH "${PP_CORE_ENGINEERING_OTA_PUBLIC_KEY}" ota_key_length)
  if(NOT ota_key_length EQUAL 182 OR NOT PP_CORE_ENGINEERING_OTA_PUBLIC_KEY MATCHES "^[0-9a-fA-F]+$")
    message(FATAL_ERROR "Core engineering OTA requires a P-256 DER public key in hex")
  endif()
  target_compile_definitions(${COMPONENT_LIB} PRIVATE
    PP_CORE_ENGINEERING_OTA=1
    PP_UPDATE_PUBLIC_KEY_HEX="${PP_CORE_ENGINEERING_OTA_PUBLIC_KEY}")
endif()
execute_process(
  COMMAND git -C "${CMAKE_CURRENT_LIST_DIR}" rev-parse HEAD
  OUTPUT_VARIABLE PP_CORE_SOURCE_COMMIT
  OUTPUT_STRIP_TRAILING_WHITESPACE
  ERROR_QUIET)
if(NOT PP_CORE_SOURCE_COMMIT)
  set(PP_CORE_SOURCE_COMMIT "unknown")
endif()

target_compile_definitions(${COMPONENT_LIB} PRIVATE
  PP_CORE_BUILD_SOURCE_COMMIT="${PP_CORE_SOURCE_COMMIT}"
  PP_MAX_ENTRIES=2
  PP_MAX_SSE_CLIENTS=4
  PP_CORE_IDF_MDNS=1
  PP_CORE_BENCH_MUG_TRACE=1)
target_compile_options(${COMPONENT_LIB} PRIVATE
  -include "${CMAKE_CURRENT_LIST_DIR}/../include/pp/s4_production_role_guard.h"
  # Match the existing integrated target's narrow treatment of legacy Browser
  # formatting warnings; all other warnings remain errors.
  -Wno-error=misleading-indentation)
