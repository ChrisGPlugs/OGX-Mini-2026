cmake_minimum_required(VERSION 3.16)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)

set(EXTERNAL_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../external)
set(EXTERNAL_CMAKE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../cmake)


include(${CMAKE_CURRENT_SOURCE_DIR}/../FWDefines.cmake)
include(${EXTERNAL_CMAKE_DIR}/init_submodules.cmake)
include(${EXTERNAL_CMAKE_DIR}/patch_libs.cmake)
include(${EXTERNAL_CMAKE_DIR}/generate_gatt_header.cmake)

init_git_submodules(${EXTERNAL_DIR}
    ${EXTERNAL_DIR}/bluepad32
    ${EXTERNAL_DIR}/libfixmath
)
apply_lib_patches(${EXTERNAL_DIR})
# BTstack >= 1.7 supports building directly from its pinned source tree.
# Do not copy its ESP32 port: the port now expects the complete source tree.
get_filename_component(BTSTACK_ROOT "${EXTERNAL_DIR}/bluepad32/external/btstack" ABSOLUTE)
set(ENV{BTSTACK_ROOT} "${BTSTACK_ROOT}")
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/components/btstack")
    message(FATAL_ERROR "Remove the old generated Firmware/ESP32/components/btstack directory before building.")
endif()
generate_gatt_header(
    ${BTSTACK_ROOT} 
    ${CMAKE_CURRENT_SOURCE_DIR}/../RP2040/src/BLEServer/att_delayed_response.gatt
    ${CMAKE_CURRENT_SOURCE_DIR}/main/BLEServer/att_delayed_response.h
    )

set(BLUEPAD32_ROOT ${EXTERNAL_DIR}/bluepad32/src/components/bluepad32)

if(NOT EXISTS ${BLUEPAD32_ROOT})
    message(FATAL_ERROR "External directory not found: ${BLUEPAD32_ROOT}")
endif()

set(EXTRA_COMPONENT_DIRS 
    ${BLUEPAD32_ROOT}/..
    ${CMAKE_CURRENT_SOURCE_DIR}/components
)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
# Register BTstack's build properties and component directories before ESP-IDF
# executes its restricted component dependency discovery pass.
include("${BTSTACK_ROOT}/port/esp32/components/btstack/cmake/BTstack_project.cmake")
project("${FW_NAME}-${FW_VERSION}-ESP32")
# Compile the extra LE tracing only for the DynaMight ESP32 image.
if(OGXM_DYNAMIGHT_DVD_DONGLE)
    idf_component_get_property(_ogxm_bp32_target bluepad32 COMPONENT_LIB)
    target_compile_definitions(${_ogxm_bp32_target} PRIVATE OGXM_DYNAMIGHT_DVD_DONGLE=1)
endif()

idf_build_set_property(COMPILE_OPTIONS 
    "-w" 
    "-Wno-error"
    APPEND)
