cmake_minimum_required(VERSION 3.13)

include(${CMAKE_CURRENT_LIST_DIR}/../FWDefines.cmake)

set(CMAKE_C_COMPILER arm-none-eabi-gcc)
set(CMAKE_CXX_COMPILER arm-none-eabi-g++)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(SRC ${CMAKE_CURRENT_LIST_DIR}/src)
set(EXTERNAL_DIR ${CMAKE_CURRENT_LIST_DIR}/../external)
set(PICOSDK_VERSION_TAG "2.1.0")

# Default Pico SDK path when not set (e.g. by CMake Tools or command line)
if(NOT PICO_SDK_PATH)
    set(PICO_SDK_PATH ${EXTERNAL_DIR}/pico-sdk CACHE PATH "Path to Pico SDK")
endif()

include(${CMAKE_CURRENT_LIST_DIR}/../cmake/init_submodules.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/../cmake/patch_libs.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/../cmake/generate_gatt_header.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/cmake/get_pico_sdk.cmake)

set(PICO_PIO_USB_PATH ${EXTERNAL_DIR}/Pico-PIO-USB)
set(PICO_TINYUSB_PATH ${EXTERNAL_DIR}/tinyusb)
set(BLUEPAD32_ROOT ${EXTERNAL_DIR}/bluepad32)
set(BTSTACK_ROOT ${BLUEPAD32_ROOT}/external/btstack)
set(PICO_BTSTACK_PATH ${BTSTACK_ROOT})
set(LIBFIXMATH_PATH ${EXTERNAL_DIR}/libfixmath)

#get_pico_sdk(${EXTERNAL_DIR} ${PICOSDK_VERSION_TAG})
init_git_submodules(${EXTERNAL_DIR}
    ${BLUEPAD32_ROOT}
    ${PICO_TINYUSB_PATH}
)
apply_lib_patches(${EXTERNAL_DIR})

set(SOURCES_BOARD 
    ${SRC}/main.cpp

    ${SRC}/OGXMini/OGXMini.cpp
    ${SRC}/OGXMini/Board/Standard.cpp
    ${SRC}/OGXMini/Board/PicoW.cpp
    ${SRC}/OGXMini/Board/Four_Channel_I2C.cpp
    ${SRC}/OGXMini/Board/ESP32_Bluepad32_I2C.cpp
    ${SRC}/OGXMini/Board/ESP32_Blueretro_I2C.cpp

    ${SRC}/Diagnostics/Diagnostics.cpp
    ${SRC}/Diagnostics/DiagnosticsBoard.cpp
    ${SRC}/Diagnostics/CrashHandler.cpp

    ${SRC}/TaskQueue/TaskQueue.cpp

    ${SRC}/Input/InputSlot.cpp

    ${SRC}/Board/ogxm_log.cpp
    ${SRC}/Board/esp32_api.cpp
    ${SRC}/Board/board_api.cpp
    ${SRC}/Board/board_api_private/board_api_led.cpp
    ${SRC}/Board/board_api_private/board_api_rgb.cpp
    ${SRC}/Board/board_api_private/board_api_bt.cpp
    ${SRC}/Board/board_api_private/board_api_usbh.cpp
    
    ${SRC}/UserSettings/UserSettings.cpp
    ${SRC}/UserSettings/DongleSettings.cpp
    ${SRC}/UserSettings/UserProfile.cpp
    ${SRC}/UserSettings/JoystickSettings.cpp
    ${SRC}/UserSettings/TriggerSettings.cpp

    ${SRC}/USBDevice/tud_callbacks.cpp
    ${SRC}/USBDevice/DeviceManager.cpp
    ${SRC}/USBDevice/DeviceDriver/DeviceDriver.cpp
    ${SRC}/USBDevice/DeviceDriver/PSClassic/PSClassic.cpp
    ${SRC}/USBDevice/DeviceDriver/PS3/PS3.cpp
    ${SRC}/USBDevice/DeviceDriver/PS4/PS4.cpp
    ${SRC}/USBDevice/DeviceDriver/Steam/Steam.cpp
    ${SRC}/USBDevice/DeviceDriver/Steam/SteamTouchpad.cpp
    ${SRC}/USBDevice/DeviceDriver/Switch/Switch.cpp
    ${SRC}/USBDevice/DeviceDriver/Switch/SwitchImu.cpp
    ${SRC}/USBDevice/DeviceDriver/Switch/HdRumble.cpp
    ${SRC}/USBDevice/DeviceDriver/WiiU/WiiU.cpp
    ${SRC}/USBDevice/DeviceDriver/Wii/Wii.cpp
    ${SRC}/USBDevice/DeviceDriver/PS1PS2/PS1PS2.cpp
    ${SRC}/USBDevice/DeviceDriver/PS1PS2/controller_simulator.c
    ${SRC}/USBDevice/DeviceDriver/GameCube/GameCube.cpp
    ${SRC}/USBDevice/DeviceDriver/GameCube/gamecube_device.c
    ${SRC}/USBDevice/DeviceDriver/Dreamcast/Dreamcast.cpp
    ${SRC}/USBDevice/DeviceDriver/N64/N64.cpp
    ${SRC}/USBDevice/DeviceDriver/N64/n64_device.c
    ${SRC}/USBDevice/DeviceDriver/XInput/XInput.cpp
    ${SRC}/USBDevice/DeviceDriver/XboxOG/XboxOG_GP.cpp
    ${SRC}/USBDevice/DeviceDriver/XboxOG/XboxOG_SB.cpp
    ${SRC}/USBDevice/DeviceDriver/XboxOG/XboxOG_XR.cpp
    ${SRC}/USBDevice/DeviceDriver/DInput/DInput.cpp
    ${SRC}/USBDevice/DeviceDriver/WebApp/WebApp.cpp
    ${SRC}/USBDevice/DeviceDriver/XInput/tud_xinput/tud_xinput.cpp
    ${SRC}/USBDevice/DeviceDriver/XboxOG/tud_xid/tud_xid.cpp

    ${SRC}/USBHost/GPIOHost/GPIOHost.cpp
    ${SRC}/USBHost/GPIOHost/psx_host/psx_host.c
    ${SRC}/USBHost/GPIOHost/joybus_host/joybus_controller.c
    ${SRC}/USBHost/GPIOHost/joybus_host/n64_host.c
    ${SRC}/USBHost/GPIOHost/dreamcast_host/MapleBus.cpp
    # libxsm3 for Xbox 360 (XSM3) authentication in XInput mode
    ${EXTERNAL_DIR}/libxsm3/xsm3.c
    ${EXTERNAL_DIR}/libxsm3/usbdsec.c
    ${EXTERNAL_DIR}/libxsm3/excrypt_des.c
    ${EXTERNAL_DIR}/libxsm3/excrypt_parve.c
    ${EXTERNAL_DIR}/libxsm3/excrypt_sha.c
)
set(LIBS_BOARD
    # Base
    pico_stdlib
    pico_multicore
    pico_rand
    pico_unique_id
    hardware_timer
    hardware_clocks
    hardware_flash
    tinyusb_device
    tinyusb_board
    # UART
    hardware_uart
    hardware_irq
    #fix16
    libfixmath
)
set(INC_DIRS_BOARD
)

# Config options

option(OGXM_SWITCH2_HID_RAW_LOG "UART: log Switch 2 Pro (0x2069) 64B HID when the 3 digital button bytes change only (Debug)" OFF)
option(OGXM_BT_CLEAR_KEYS_ON_BOOT "Debug: erase all Bluetooth bonds once at BT stack ready (do not leave on)" OFF)

set(MAX_GAMEPADS 1 CACHE STRING "Set number of gamepads, 1 to 4")
if (MAX_GAMEPADS GREATER 4 OR MAX_GAMEPADS LESS 1)
    message(FATAL_ERROR "MAX_GAMEPADS must be between 1 and 4")
endif()
add_definitions(-DMAX_GAMEPADS=${MAX_GAMEPADS})

set(OGXM_BOARD "PI_PICO" CACHE STRING "Set board type, options can be found in src/board_config.h")
set(FLASH_SIZE_MB 2)
set(PICO_BOARD none)

if (OGXM_BOARD STREQUAL "PI_PICO")
    add_compile_definitions(CONFIG_OGXM_BOARD_PI_PICO=1)
    set(EN_RGB TRUE)
    set(EN_USB_HOST TRUE)

elseif (OGXM_BOARD STREQUAL "PI_PICO2")
    add_compile_definitions(CONFIG_OGXM_BOARD_PI_PICO2=1)
    set(EN_RGB TRUE)
    set(EN_USB_HOST TRUE)
    set(PICO_BOARD pico2)
    set(PICO_PLATFORM rp2350)
    set(FLASH_SIZE_MB 4)

elseif(OGXM_BOARD STREQUAL "PI_PICOW")
    add_compile_definitions(CONFIG_OGXM_BOARD_PI_PICOW=1)
    set(EN_BLUETOOTH TRUE)
    set(EN_USB_HOST TRUE)
    set(EN_RGB TRUE)
    set(PICO_BOARD pico_w)

elseif(OGXM_BOARD STREQUAL "PI_PICO2W")
    add_compile_definitions(CONFIG_OGXM_BOARD_PI_PICO2W=1)
    set(EN_RGB TRUE)
    set(EN_BLUETOOTH TRUE)
    set(EN_USB_HOST TRUE)  # PIO USB host for Wii mode (controller on external USB)
    set(PICO_BOARD pico2_w)
    set(PICO_PLATFORM rp2350)
    set(FLASH_SIZE_MB 4)

elseif(OGXM_BOARD STREQUAL "ADAFRUIT_FEATHER")
    add_compile_definitions(CONFIG_OGXM_BOARD_ADAFRUIT_FEATHER=1)
    set(EN_USB_HOST TRUE)
    set(EN_RGB TRUE)
    set(FLASH_SIZE_MB 8)

elseif(OGXM_BOARD STREQUAL "RP2040_ZERO")
    add_compile_definitions(CONFIG_OGXM_BOARD_RP2040_ZERO=1)
    set(EN_USB_HOST TRUE)
    set(EN_RGB TRUE)

# elseif(OGXM_BOARD STREQUAL "INTERNAL_4CH")
#     set(EN_USB_HOST TRUE)
#     set(EN_4CH TRUE)

elseif(OGXM_BOARD STREQUAL "EXTERNAL_4CH_I2C")
    add_compile_definitions(CONFIG_OGXM_BOARD_EXTERNAL_4CH=1)
    set(EN_USB_HOST TRUE)
    set(EN_4CH TRUE)
    set(EN_RGB TRUE)

elseif(OGXM_BOARD STREQUAL "ESP32_BLUEPAD32_I2C" OR OGXM_BOARD STREQUAL "DYNAMIGHT_DVD_DONGLE")
    add_compile_definitions(CONFIG_OGXM_BOARD_ESP32_BLUEPAD32_I2C=1)
    if(OGXM_BOARD STREQUAL "DYNAMIGHT_DVD_DONGLE")
        # Settings/animation on RP2040; physical output on ESP32, no Pico PIO.
        add_compile_definitions(CONFIG_OGXM_DYNAMIGHT_DVD_DONGLE=1 CONFIG_EN_RGB=1 CONFIG_EN_RGB_REMOTE=1)
    endif()
    set(EN_ESP32 TRUE)
    set(EN_UART_BRIDGE TRUE)

    if(OGXM_RETAIL STREQUAL "TRUE")
        message(STATUS "Retail mode enabled.")
        add_compile_definitions(OGXM_RETAIL=1)
    endif()

elseif(OGXM_BOARD STREQUAL "ESP32_BLUERETRO_I2C")
    add_compile_definitions(CONFIG_OGXM_BOARD_ESP32_BLUERETRO_I2C=1)
    set(EN_ESP32 TRUE)
    set(EN_BLUERETRO_I2C TRUE)
    set(EN_UART_BRIDGE TRUE)

    if(OGXM_RETAIL STREQUAL "TRUE")
        message(STATUS "Retail mode enabled.")
        add_compile_definitions(OGXM_RETAIL=1)
    endif()

elseif(OGXM_BOARD STREQUAL "RP2350_USB_A")
    add_compile_definitions(CONFIG_OGXM_BOARD_RP2350_USB_A=1)
    # Apply only to this diagnostic board. Pinned library patches are checked
    # for both clean application and already-applied state.
    ogxm_apply_patch_series("PIO USB host recovery" "${PICO_PIO_USB_PATH}"
        "${EXTERNAL_DIR}/patches/pio_usb_host_recovery.diff")
    ogxm_apply_patch_series("TinyUSB host enumeration trace" "${PICO_TINYUSB_PATH}"
        "${EXTERNAL_DIR}/patches/tinyusb_host_enum_trace.diff")
    set(EN_USB_HOST TRUE)
    set(PICO_PLATFORM rp2350)
    set(EN_RGB TRUE)
    set(FLASH_SIZE_MB 2)

elseif(OGXM_BOARD STREQUAL "RP2350_ZERO")
    add_compile_definitions(CONFIG_OGXM_BOARD_RP2350_ZERO=1)
    set(EN_USB_HOST TRUE)
    set(PICO_PLATFORM rp2350)
    set(EN_RGB TRUE)
    set(FLASH_SIZE_MB 2)

elseif(OGXM_BOARD STREQUAL "RP2040_XIAO")
    add_compile_definitions(CONFIG_OGXM_BOARD_RP2040_XIAO=1)
    set(EN_USB_HOST TRUE)
    set(EN_RGB TRUE)

elseif(OGXM_BOARD STREQUAL "RP2354")
    add_compile_definitions(CONFIG_OGXM_BOARD_RP2354=1)
    set(EN_BLUETOOTH TRUE)
    set(EN_USB_HOST TRUE)
    set(PICO_BOARD pico2_w)
    set(PICO_PLATFORM rp2350)
    set(FLASH_SIZE_MB 4)

elseif(OGXM_BOARD STREQUAL "OGX_LIVE")
    # nightowl3090/OGX-LIVE: bare RP2040, W25Q128 16MB flash, PIO USB host GP10/11 (USB-A)
    add_compile_definitions(CONFIG_OGXM_BOARD_OGX_LIVE=1)
    set(EN_USB_HOST TRUE)
    set(FLASH_SIZE_MB 16)

else()
    message(FATAL_ERROR "Invalid OGXM_BOARD value. See options in src/Board/Config.h")

endif()

# Optional: default or lock USB output mode.
# OGXM_FIXED_DRIVER = one of: XINPUT, DINPUT, XBOXOG, XBOXOG_SB, XBOXOG_XR, SWITCH, WIIU, WII, PS3, PSCLASSIC, WEBAPP, PS1PS2, GAMECUBE, DREAMCAST, N64, PS4, STEAM.
#   Empty = use first valid driver as default, combos enabled.
#   Set = use that mode as default (first boot / NVS init). If OGXM_FIXED_DRIVER_ALLOW_COMBOS=OFF (default):
#     combos disabled, mode locked. If OGXM_FIXED_DRIVER_ALLOW_COMBOS=ON: default is this mode, combos still work.
set(OGXM_FIXED_DRIVER "" CACHE STRING "Default/lock output mode. One of: XINPUT, DINPUT, XBOXOG, XBOXOG_SB, XBOXOG_XR, SWITCH, WIIU, WII, PS3, PSCLASSIC, WEBAPP, PS1PS2, GAMECUBE, DREAMCAST, N64, PS4, STEAM. Empty = combos enabled.")
set(OGXM_FIXED_DRIVER_ALLOW_COMBOS OFF CACHE BOOL "If OGXM_FIXED_DRIVER is set: ON = use it as default but allow combos to change mode; OFF = lock to that mode, combos disabled.")
if(OGXM_FIXED_DRIVER)
    add_compile_definitions(CONFIG_OGXM_FIXED_DRIVER=1)
    # WII is build-only: no combos to switch into or out of Wii.
    if(OGXM_FIXED_DRIVER_ALLOW_COMBOS AND NOT (OGXM_FIXED_DRIVER STREQUAL "WII"))
        add_compile_definitions(CONFIG_OGXM_FIXED_DRIVER_ALLOW_COMBOS=1)
    endif()
    if(OGXM_FIXED_DRIVER STREQUAL "XBOXOG")
        add_compile_definitions(OGXM_FIXED_DRIVER_TYPE=1)
    elseif(OGXM_FIXED_DRIVER STREQUAL "XBOXOG_SB")
        add_compile_definitions(OGXM_FIXED_DRIVER_TYPE=2)
    elseif(OGXM_FIXED_DRIVER STREQUAL "XBOXOG_XR")
        add_compile_definitions(OGXM_FIXED_DRIVER_TYPE=3)
    elseif(OGXM_FIXED_DRIVER STREQUAL "XINPUT")
        add_compile_definitions(OGXM_FIXED_DRIVER_TYPE=4)
    elseif(OGXM_FIXED_DRIVER STREQUAL "PS3")
        add_compile_definitions(OGXM_FIXED_DRIVER_TYPE=5)
    elseif(OGXM_FIXED_DRIVER STREQUAL "DINPUT")
        add_compile_definitions(OGXM_FIXED_DRIVER_TYPE=6)
    elseif(OGXM_FIXED_DRIVER STREQUAL "PSCLASSIC")
        add_compile_definitions(OGXM_FIXED_DRIVER_TYPE=7)
    elseif(OGXM_FIXED_DRIVER STREQUAL "SWITCH")
        add_compile_definitions(OGXM_FIXED_DRIVER_TYPE=8)
    elseif(OGXM_FIXED_DRIVER STREQUAL "WIIU")
        add_compile_definitions(OGXM_FIXED_DRIVER_TYPE=9)
    elseif(OGXM_FIXED_DRIVER STREQUAL "WII")
        add_compile_definitions(OGXM_FIXED_DRIVER_TYPE=10)
    elseif(OGXM_FIXED_DRIVER STREQUAL "PS1PS2")
        add_compile_definitions(OGXM_FIXED_DRIVER_TYPE=11)
    elseif(OGXM_FIXED_DRIVER STREQUAL "GAMECUBE")
        add_compile_definitions(OGXM_FIXED_DRIVER_TYPE=12)
    elseif(OGXM_FIXED_DRIVER STREQUAL "DREAMCAST")
        add_compile_definitions(OGXM_FIXED_DRIVER_TYPE=13)
    elseif(OGXM_FIXED_DRIVER STREQUAL "N64")
        add_compile_definitions(OGXM_FIXED_DRIVER_TYPE=14)
    elseif(OGXM_FIXED_DRIVER STREQUAL "PS4")
        add_compile_definitions(OGXM_FIXED_DRIVER_TYPE=15)
    elseif(OGXM_FIXED_DRIVER STREQUAL "STEAM")
        add_compile_definitions(OGXM_FIXED_DRIVER_TYPE=16)
    elseif(OGXM_FIXED_DRIVER STREQUAL "WEBAPP")
        add_compile_definitions(OGXM_FIXED_DRIVER_TYPE=100)
    else()
        message(FATAL_ERROR "OGXM_FIXED_DRIVER must be one of: XINPUT, DINPUT, XBOXOG, XBOXOG_SB, XBOXOG_XR, SWITCH, WIIU, WII, PS3, PSCLASSIC, WEBAPP, PS1PS2, GAMECUBE, DREAMCAST, N64, PS4, STEAM")
    endif()
    if(OGXM_FIXED_DRIVER STREQUAL "WII")
        message(STATUS "Wii-only build: ${OGXM_FIXED_DRIVER} (combos disabled, build option only)")
    elseif(OGXM_FIXED_DRIVER_ALLOW_COMBOS)
        message(STATUS "Default output mode: ${OGXM_FIXED_DRIVER} (combos enabled)")
    else()
        message(STATUS "Fixed output mode: ${OGXM_FIXED_DRIVER} (combos disabled)")
    endif()
endif()

# Do not add -DOGXM_BOARD here; Config.h defines OGXM_BOARD from CONFIG_OGXM_BOARD_* to avoid redefinition warnings

# Main loop delay (microseconds). 0 = lowest latency (default). Set to 250+ for lower CPU.
set(MAIN_LOOP_DELAY_US 0 CACHE STRING "Main loop delay in microseconds; 0 = low latency (default)")
add_compile_definitions(MAIN_LOOP_DELAY_US=${MAIN_LOOP_DELAY_US})

# Joy-Con motion defaults (adapter options, UserSettings/DongleSettings: users can change them
# from the web app; these only set the defaults).
set(OGXM_JOYCON_PAIR_IMU_SIDE "RIGHT" CACHE STRING "Joy-Con half providing motion in a merged pair (RIGHT|LEFT)")
set(OGXM_JOYCON_PAIR_ORIENTATION "VERTICAL" CACHE STRING "Merged Joy-Con pair orientation (VERTICAL|HORIZONTAL)")
set(OGXM_JOYCON_SOLO_ORIENTATION "HORIZONTAL" CACHE STRING "Single Joy-Con orientation (VERTICAL|HORIZONTAL)")
set_property(CACHE OGXM_JOYCON_PAIR_IMU_SIDE PROPERTY STRINGS RIGHT LEFT)
set_property(CACHE OGXM_JOYCON_PAIR_ORIENTATION PROPERTY STRINGS VERTICAL HORIZONTAL)
set_property(CACHE OGXM_JOYCON_SOLO_ORIENTATION PROPERTY STRINGS VERTICAL HORIZONTAL)
foreach(_opt IN ITEMS OGXM_JOYCON_PAIR_IMU_SIDE:RIGHT:LEFT OGXM_JOYCON_PAIR_ORIENTATION:HORIZONTAL:VERTICAL
                      OGXM_JOYCON_SOLO_ORIENTATION:HORIZONTAL:VERTICAL)
    string(REPLACE ":" ";" _parts "${_opt}")
    list(GET _parts 0 _name)
    list(GET _parts 1 _true_value)
    list(GET _parts 2 _false_value)
    if (NOT ${_name} STREQUAL _true_value AND NOT ${_name} STREQUAL _false_value)
        message(FATAL_ERROR "${_name} must be ${_true_value} or ${_false_value}, got '${${_name}}'")
    endif()
endforeach()
if (OGXM_JOYCON_PAIR_IMU_SIDE STREQUAL "RIGHT")
    add_compile_definitions(OGXM_JOYCON_PAIR_IMU_RIGHT=1)
else()
    add_compile_definitions(OGXM_JOYCON_PAIR_IMU_RIGHT=0)
endif()
if (OGXM_JOYCON_PAIR_ORIENTATION STREQUAL "HORIZONTAL")
    add_compile_definitions(OGXM_JOYCON_PAIR_HORIZONTAL=1)
else()
    add_compile_definitions(OGXM_JOYCON_PAIR_HORIZONTAL=0)
endif()
if (OGXM_JOYCON_SOLO_ORIENTATION STREQUAL "HORIZONTAL")
    add_compile_definitions(OGXM_JOYCON_SOLO_HORIZONTAL=1)
else()
    add_compile_definitions(OGXM_JOYCON_SOLO_HORIZONTAL=0)
endif()
message(STATUS "Joy-Con motion: pair IMU ${OGXM_JOYCON_PAIR_IMU_SIDE}, pair ${OGXM_JOYCON_PAIR_ORIENTATION}, solo ${OGXM_JOYCON_SOLO_ORIENTATION}")

# Diagnostic-only option, scoped to Wi-Fi Pico boards with native USB device mode.
option(OGXM_DIAG_BT_ONLY "Disable PIO USB host for Bluetooth diagnostics" OFF)
if(OGXM_DIAG_BT_ONLY)
    if(NOT (OGXM_BOARD STREQUAL "PI_PICOW" OR OGXM_BOARD STREQUAL "PI_PICO2W"))
        message(FATAL_ERROR "OGXM_DIAG_BT_ONLY requires PI_PICOW or PI_PICO2W")
    endif()
    if(OGXM_FIXED_DRIVER STREQUAL "WII")
        message(FATAL_ERROR "OGXM_DIAG_BT_ONLY does not support Wii output (requires USB host)")
    endif()
    set(EN_USB_HOST FALSE)
    add_compile_definitions(CONFIG_OGXM_DIAG_BT_ONLY=1)
    message(STATUS "BT-only diagnostic: USB host disabled; native USB device retained.")
endif()

# Cyclone2Trace also owns the shared Bluetooth/XInput face-map state.
if(EN_USB_HOST OR EN_BLUETOOTH)
    list(APPEND SOURCES_BOARD
        ${SRC}/USBHost/HostDriver/GameSirCyclone2/GameSirCyclone2Trace.cpp
    )
endif()

if(EN_USB_HOST)
    message(STATUS "USB host enabled.")
    add_compile_definitions(CONFIG_EN_USB_HOST=1)
    list(APPEND SOURCES_BOARD
        ${SRC}/USBHost/tuh_callbacks.cpp
        ${SRC}/USBHost/PioUsbRelease.c
        # HID
        ${SRC}/USBHost/HostDriver/DInput/DInput.cpp
        ${SRC}/USBHost/HostDriver/PSClassic/PSClassic.cpp
        ${SRC}/USBHost/HostDriver/SwitchWired/SwitchWired.cpp
        ${SRC}/USBHost/HostDriver/SwitchPro/SwitchPro.cpp
        ${SRC}/USBHost/HostDriver/SwitchPro/Switch2ProHost.cpp
        ${SRC}/USBHost/HostDriver/PS5/PS5.cpp
        ${SRC}/USBHost/HostDriver/PS4/PS4.cpp
        ${SRC}/USBHost/HostDriver/PS3/PS3.cpp
        ${SRC}/USBHost/HostDriver/N64/N64.cpp
        ${SRC}/USBHost/HostDriver/HIDGeneric/HIDGeneric.cpp
        ${SRC}/USBHost/HostDriver/FlydigiApex4Wukong/FlydigiApex4Wukong.cpp
        ${SRC}/USBHost/HostDriver/GameSirCyclone2/GameSirCyclone2.cpp
        ${SRC}/USBHost/HostDriver/GameSirCyclone2/Cyclone2SwitchWired.cpp
        ${SRC}/USBHost/HostDriver/GameSirCyclone2/Cyclone2Ds4Wired.cpp
        ${SRC}/USBHost/HostDriver/GameSirCyclone2/Cyclone2HidPassive.cpp
        ${SRC}/USBHost/HostDriver/GameSirG7Pro/GameSirG7Pro.cpp

        ${SRC}/USBHost/HIDParser/HIDJoystick.cpp
        ${SRC}/USBHost/HIDParser/HIDReportDescriptor.cpp
        ${SRC}/USBHost/HIDParser/HIDReportDescriptorElements.cpp
        ${SRC}/USBHost/HIDParser/HIDReportDescriptorUsages.cpp
        ${SRC}/USBHost/HIDParser/HIDUtils.cpp

        # XInput
        ${SRC}/USBHost/HostDriver/XInput/XboxOG.cpp
        ${SRC}/USBHost/HostDriver/XInput/XboxOne.cpp
        ${SRC}/USBHost/HostDriver/XInput/Xbox360.cpp
        ${SRC}/USBHost/HostDriver/XInput/Xbox360W.cpp
        ${SRC}/USBHost/HostDriver/XInput/tuh_xinput/tuh_xinput.cpp
        ${SRC}/USBHost/HostDriver/VictrixGambit/VictrixGambit.cpp
    )
    list(APPEND LIBS_BOARD
        tinyusb_host
        tinyusb_pico_pio_usb
    )
endif()

if(EN_BLUETOOTH)
    add_compile_definitions(CONFIG_EN_BLUETOOTH=1)
    message(STATUS "Bluetooth enabled.")

    generate_gatt_header(${BTSTACK_ROOT} ${SRC}/BLEServer/att_delayed_response.gatt ${SRC}/BLEServer/att_delayed_response.h)
    
    list(APPEND SOURCES_BOARD
        ${SRC}/Bluepad32/Bluepad32.cpp
        ${SRC}/Bluepad32/ClassicPairingDebug.cpp
        ${SRC}/Bluepad32/JoyConSettings.cpp
        ${SRC}/BLEServer/BLEServer.cpp
        ${SRC}/USBHost/HostDriver/FlydigiApex4Wukong/FlydigiApex4WukongBtProbe.cpp
        ${SRC}/USBHost/HostDriver/FlydigiApex4Wukong/FlydigiApex4WukongBt.cpp
        ${SRC}/USBHost/HostDriver/FlydigiApex4Wukong/FlydigiApex4WukongBtL2cap.cpp
        ${SRC}/USBHost/HostDriver/GameSirCyclone2/Cyclone2BtProbe.cpp
        ${SRC}/USBHost/HostDriver/GameSirG7Pro/GameSirG7ProBt.cpp
    )
    list(APPEND INC_DIRS_BOARD
        ${SRC}
        ${BTSTACK_ROOT}/3rd-party/bluedroid/encoder/include
        ${BTSTACK_ROOT}/3rd-party/bluedroid/decoder/include
    )
    list(APPEND LIBS_BOARD
        pico_cyw43_arch_none
        pico_btstack_classic
        pico_btstack_cyw43
        bluepad32
    )

    # Wii mode: Wiimote BT emulator (Pico W/2W with USB host)
    if(EN_USB_HOST AND (OGXM_BOARD STREQUAL "PI_PICOW" OR OGXM_BOARD STREQUAL "PI_PICO2W" OR OGXM_BOARD STREQUAL "RP2354"))
        message(STATUS "Wii Wiimote lib enabled.")
        list(APPEND SOURCES_BOARD
            ${SRC}/Wii/utils.c
            ${SRC}/Wii/WiiReportConverter.cpp
            ${SRC}/Wii/wiimote-lib/wiimote_btstack.c
            ${SRC}/Wii/wiimote-lib/wiimote.c
            ${SRC}/Wii/wiimote-lib/wm_reports.c
            ${SRC}/Wii/wiimote-lib/motion.c
            ${SRC}/Wii/wiimote-lib/wm_crypto.c
            ${SRC}/Wii/wiimote-lib/inet.c
        )
        list(APPEND INC_DIRS_BOARD
            ${SRC}/Wii
            ${SRC}/Wii/wiimote-lib
        )
    endif()
endif()

if(EN_RGB)
    add_compile_definitions(CONFIG_EN_RGB=1)
    message(STATUS "RGB enabled.")
    list(APPEND SOURCES_BOARD
        ${SRC}/Board/Pico_WS2812/WS2812.cpp
    )
    list(APPEND LIBS_BOARD
        hardware_pio
    )
endif()

if(EN_4CH)
    add_compile_definitions(CONFIG_EN_4CH=1)
    message(STATUS "4CH enabled.")
    # list(APPEND SOURCES_BOARD
    #     ${SRC}/I2CDriver/4Channel/I2CMaster.cpp
    #     ${SRC}/I2CDriver/4Channel/I2CSlave.cpp
    # )
    list(APPEND LIBS_BOARD
        hardware_i2c
        pico_i2c_slave
    )
endif()

if(EN_ESP32)
    add_compile_definitions(CONFIG_EN_ESP32=1)
    message(STATUS "ESP32 enabled.")
    if (EN_BLUERETRO_I2C)
        # Nothing
    else()
        list(APPEND LIBS_BOARD
            pico_i2c_slave
        )
    endif()
    list(APPEND LIBS_BOARD
        hardware_i2c
        hardware_pio
        hardware_dma
    )
endif()

if(EN_UART_BRIDGE)
    add_compile_definitions(CONFIG_EN_UART_BRIDGE=1)
    message(STATUS "UART bridge enabled.")
    list(APPEND SOURCES_BOARD
        ${SRC}/USBDevice/DeviceDriver/UARTBridge/UARTBridge.cpp
        ${SRC}/USBDevice/DeviceDriver/UARTBridge/uart_bridge/uart_bridge.c
    )
endif()

string(TIMESTAMP CURRENT_DATETIME "%Y-%m-%d %H:%M:%S")
add_compile_definitions(BUILD_DATETIME="${CURRENT_DATETIME}")
add_compile_definitions(FIRMWARE_NAME="${FW_NAME}")
add_compile_definitions(FIRMWARE_VERSION="${FW_VERSION}")
add_compile_definitions(OGXM_BOARD_NAME="${OGXM_BOARD}")
# panic() records the message for the diagnostics and reboots (Diagnostics/CrashHandler.cpp).
add_compile_definitions(PICO_PANIC_FUNCTION=ogxm_panic)
add_compile_definitions(PICO_FLASH_SIZE_BYTES=${FLASH_SIZE_MB}*1024*1024)
# Versioned settings reserve the last 48 KiB, with the SDK's Bluetooth
# pairing banks remaining in the last 8 KiB at their historical location.
math(EXPR OGXM_FLASH_BYTES "${FLASH_SIZE_MB} * 1024 * 1024")
math(EXPR OGXM_BT_OFFSET "${OGXM_FLASH_BYTES} - 8192")
add_compile_definitions(PICO_FLASH_BANK_STORAGE_OFFSET=${OGXM_BT_OFFSET})
add_compile_definitions(PICO_FLASH_BANK_TOTAL_SIZE=8192)
set(OGXM_SETTINGS_FORK_ID "bd55d06f-bcce-48a3-ada9-7fa374b268e4" CACHE STRING "Stable settings lineage UUID")
if(NOT OGXM_SETTINGS_FORK_ID MATCHES "^[0-9a-fA-F-]+$")
    message(FATAL_ERROR "Invalid settings lineage UUID")
endif()
# Canonical repository identity distinguishes forks even when they retain the UUID.
set(OGXM_SETTINGS_REPOSITORY "$ENV{GITHUB_REPOSITORY}" CACHE STRING "Settings repository identity (owner/repo)")
if(NOT OGXM_SETTINGS_REPOSITORY)
    execute_process(COMMAND git config --get remote.origin.url
        WORKING_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}" OUTPUT_VARIABLE settings_origin
        OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    if(settings_origin MATCHES "github[.]com[:/]([^/]+/[^/]+)$")
        set(OGXM_SETTINGS_REPOSITORY "${CMAKE_MATCH_1}")
        string(REGEX REPLACE "[.]git$" "" OGXM_SETTINGS_REPOSITORY "${OGXM_SETTINGS_REPOSITORY}")
    else()
        set(OGXM_SETTINGS_REPOSITORY "unknown")
    endif()
endif()
string(TOLOWER "${OGXM_SETTINGS_REPOSITORY}" settings_repo)
string(SHA256 settings_repo_hash "${settings_repo}")
string(SUBSTRING "${settings_repo_hash}" 0 32 settings_repo_id)
execute_process(COMMAND git rev-parse HEAD WORKING_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}"
    OUTPUT_VARIABLE settings_git OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET RESULT_VARIABLE settings_git_rc)
if(NOT settings_git_rc EQUAL 0)
    set(settings_git "unknown")
else()
    execute_process(COMMAND git diff --quiet HEAD --ignore-submodules=all
        WORKING_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}" RESULT_VARIABLE settings_dirty)
    if(NOT settings_dirty EQUAL 0)
        string(APPEND settings_git "-dirty")
    endif()
endif()
add_compile_definitions(OGXM_SETTINGS_FORK_ID="${OGXM_SETTINGS_FORK_ID}"
    OGXM_SETTINGS_REPO_ID="${settings_repo_id}" OGXM_SETTINGS_BUILD_ID="${settings_git}")

# Check for DVD dongle firmware
if(EXISTS ${SRC}/USBDevice/DeviceDriver/XboxOG/tud_xid/tud_xid_xremote_rom.h)
    message(STATUS "XRemote ROM available.")
    add_definitions(-DXREMOTE_ROM_AVAILABLE)
endif()

# RP2040-only: force generic boot2 when no Bluetooth (RP2350 boards use platform boot2)
if(NOT EN_BLUETOOTH
   AND NOT (OGXM_BOARD STREQUAL "PI_PICO2")
   AND NOT (OGXM_BOARD STREQUAL "PI_PICO2W")
   AND NOT (OGXM_BOARD STREQUAL "RP2350_USB_A")
   AND NOT (OGXM_BOARD STREQUAL "RP2350_ZERO")
   AND NOT (OGXM_BOARD STREQUAL "RP2354"))
    add_compile_definitions(PICO_BOOT_STAGE2_CHOOSE_GENERIC_03H=1)
    add_compile_definitions(PICO_XOSC_STARTUP_DELAY_MULTIPLIER=64)
endif()

# Cross-compile: skip linker in compiler check (ARM linker does not accept Windows flags)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
set(CMAKE_SYSTEM_NAME PICO)
set(CMAKE_CXX_STANDARD_LIBRARIES "")
set(CMAKE_C_STANDARD_LIBRARIES "")

# Use our Platform/PICO.cmake so CMake does not add Windows linker flags (--out-implib, etc.)
list(PREPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_LIST_DIR}/cmake)

include(${PICO_SDK_PATH}/pico_sdk_init.cmake)

project(${FW_NAME} C CXX ASM)

pico_sdk_init()

add_executable(${FW_NAME} ${SOURCES_BOARD})
if(OGXM_BOARD STREQUAL "DYNAMIGHT_DVD_DONGLE")
    target_include_directories(${FW_NAME} PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../Common")
endif()

# Opt-in, DynaMight-only embedded ESP32 installer. Normal images have no
# payload, no flasher dependency and retain their original boot behaviour.
set(OGXM_HYBRID_ESP32_IMAGE "" CACHE FILEPATH "Matched merged ESP32 BIN at flash offset zero")
option(OGXM_HYBRID_AUTOMATIC_UPDATE "Dev only: update ESP32 once on first boot of a new installer UF2" OFF)
if(OGXM_HYBRID_AUTOMATIC_UPDATE AND NOT OGXM_HYBRID_ESP32_IMAGE)
    message(FATAL_ERROR "Automatic update requires an embedded ESP32 image")
endif()
set(OGXM_ESP_SERIAL_FLASHER_DIR "" CACHE PATH "Pinned Espressif esp-serial-flasher v1.9.0 source")
if(OGXM_HYBRID_ESP32_IMAGE)
    if(NOT OGXM_BOARD STREQUAL "DYNAMIGHT_DVD_DONGLE")
        message(FATAL_ERROR "Embedded installer is only supported on DynaMight DVD Dongle")
    endif()
    if(OGXM_RETAIL STREQUAL "TRUE")
        message(FATAL_ERROR "Embedded installer is not supported in retail mode")
    endif()
    if(NOT EXISTS "${OGXM_ESP_SERIAL_FLASHER_DIR}/port/pi_pico_port.h")
        message(FATAL_ERROR "Provide the pinned ESP Serial Flasher source directory")
    endif()
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    set(OGXM_PAYLOAD_DIR "${CMAKE_CURRENT_BINARY_DIR}/hybrid_payload")
    file(MAKE_DIRECTORY "${OGXM_PAYLOAD_DIR}")
    configure_file("${OGXM_HYBRID_ESP32_IMAGE}" "${OGXM_PAYLOAD_DIR}/payload.bin" COPYONLY)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_LIST_DIR}/cmake/generate_hybrid_payload.py")
    execute_process(COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_LIST_DIR}/cmake/generate_hybrid_payload.py" "${OGXM_PAYLOAD_DIR}"
        RESULT_VARIABLE OGXM_PAYLOAD_RESULT)
    if(NOT OGXM_PAYLOAD_RESULT EQUAL 0)
        message(FATAL_ERROR "Invalid embedded ESP32 payload")
    endif()
    set(PORT PI_PICO)
    set(MD5_ENABLED ON)
    set(SERIAL_FLASHER_RESET_HOLD_TIME_MS 500)
    set(SERIAL_FLASHER_BOOT_HOLD_TIME_MS 500)
    add_subdirectory("${OGXM_ESP_SERIAL_FLASHER_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/esp_serial_flasher")
    target_link_libraries(flasher PUBLIC hardware_uart)
    target_sources(${FW_NAME} PRIVATE
        "${SRC}/HybridInstaller/HybridInstaller.cpp"
        "${OGXM_PAYLOAD_DIR}/payload.S")
    target_include_directories(${FW_NAME} PRIVATE "${OGXM_PAYLOAD_DIR}")
    target_compile_definitions(${FW_NAME} PRIVATE CONFIG_OGXM_HYBRID_INSTALLER=1)
    if(OGXM_HYBRID_AUTOMATIC_UPDATE)
        target_compile_definitions(${FW_NAME} PRIVATE CONFIG_OGXM_HYBRID_AUTO_UPDATE=1)
    endif()
    target_link_libraries(${FW_NAME} PRIVATE flasher)
endif()


# Generate identity on each build, not just at configure time: incremental
# builds after switching commits must report the actual checkout.
set(OGXM_ID_VARIANT "Multi")
if(OGXM_BOARD STREQUAL "RP2350_USB_A")
    string(APPEND OGXM_ID_VARIANT "-PIOHostTransferRecovery")
endif()
if(OGXM_FIXED_DRIVER)
    set(OGXM_ID_VARIANT "${OGXM_FIXED_DRIVER}-Fixed")
    if(OGXM_FIXED_DRIVER_ALLOW_COMBOS AND NOT OGXM_FIXED_DRIVER STREQUAL "WII")
        set(OGXM_ID_VARIANT "${OGXM_FIXED_DRIVER}-Combos")
    endif()
endif()
if(OGXM_DIAG_BT_ONLY)
    string(APPEND OGXM_ID_VARIANT "-BTOnly")
endif()
if(OGXM_RETAIL STREQUAL "TRUE")
    string(APPEND OGXM_ID_VARIANT "-Retail")
endif()
if(OGXM_HYBRID_ESP32_IMAGE)
    string(APPEND OGXM_ID_VARIANT "-HybridInstaller")
    if(OGXM_HYBRID_AUTOMATIC_UPDATE)
        string(APPEND OGXM_ID_VARIANT "-Auto")
    endif()
endif()
set(OGXM_ID_DIR "${CMAKE_CURRENT_BINARY_DIR}/build_identity")
add_custom_target(ogxm_build_identity
    COMMAND ${CMAKE_COMMAND}
        "-DSOURCE_DIR=${CMAKE_CURRENT_LIST_DIR}"
        "-DOUTPUT_DIR=${OGXM_ID_DIR}"
        "-DVARIANT=${OGXM_ID_VARIANT}"
        -P "${CMAKE_CURRENT_LIST_DIR}/cmake/build_identity.cmake"
    BYPRODUCTS "${OGXM_ID_DIR}/ogxm_build_identity.h"
    VERBATIM)
add_dependencies(${FW_NAME} ogxm_build_identity)
target_include_directories(${FW_NAME} PRIVATE "${OGXM_ID_DIR}")


set(BUILD_STR "")

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    message(STATUS "Debug build enabled (UART logging at 115200; TinyUSB host prevents USB CDC stdio — use UART TX pin, see CMakeLists UART message).")
    set(BUILD_STR "-Debug")

    # Pico W/2W: use UART1 on GP4 (TX) / GP5 (RX) - valid UART pins, avoids PIO USB (GP0/1) in Wii mode
    # Note: GP10/11 are not valid UART pins on RP2040/RP2350
    if(OGXM_BOARD STREQUAL "PI_PICOW" OR OGXM_BOARD STREQUAL "PI_PICO2W" OR OGXM_BOARD STREQUAL "RP2354")
        set(TX_PIN 4)
        set(RX_PIN 5)
    else()
        set(TX_PIN 0)
        set(RX_PIN 1)
    endif()
    set(UART_PORT)

    include(${CMAKE_CURRENT_LIST_DIR}/cmake/get_pico_uart_port.cmake)
    get_pico_uart_port(${TX_PIN} UART_PORT)

    message(STATUS "UART port: ${UART_PORT}, TX: ${TX_PIN}, RX: ${RX_PIN}")

    # USB CDC stdio is disabled by Pico SDK when TinyUSB host is linked; OGXM_LOG uses printf → UART only.
    pico_enable_stdio_usb(${FW_NAME} 0)
    pico_enable_stdio_uart(${FW_NAME} 1)
    target_compile_definitions(${FW_NAME} PRIVATE
        PICO_DEFAULT_UART=${UART_PORT}
        PICO_DEFAULT_UART_TX_PIN=${TX_PIN}
        PICO_DEFAULT_UART_RX_PIN=${RX_PIN}
    )
 
    add_compile_definitions(CFG_TUSB_DEBUG=1)
    add_compile_definitions(OGXM_DEBUG=1)
    add_compile_definitions(CONFIG_OGXM_DEBUG=1)

    if(OGXM_SWITCH2_HID_RAW_LOG)
        target_compile_definitions(${FW_NAME} PRIVATE OGXM_SWITCH2_HID_RAW_LOG=1)
        message(STATUS "OGXM_SWITCH2_HID_RAW_LOG: UART hex when Switch 2 Pro 3 digital button bytes change")
    endif()
    if(OGXM_BT_CLEAR_KEYS_ON_BOOT)
        target_compile_definitions(${FW_NAME} PRIVATE OGXM_BT_CLEAR_KEYS_ON_BOOT=1)
        message(STATUS "OGXM_BT_CLEAR_KEYS_ON_BOOT: will erase Bluetooth bonds at stack ready (Debug diagnostic)")
    endif()

    target_compile_options(${FW_NAME} PRIVATE
        -Wall                # Enable most warnings
        -Wextra              # Enable extra warnings
        -Wconversion         # Warn on type conversion issues
        -Wsign-conversion    # Warn on sign conversion issues
        -Wno-unused-parameter # Disable warnings for unused parameters
        # -Werror              # Treat warnings as errors
    )

elseif(CMAKE_BUILD_TYPE STREQUAL "Release")
    pico_enable_stdio_uart(${FW_NAME} 0)
    add_compile_definitions(CFG_TUSB_DEBUG=0)
    add_compile_options(
        -O3                     # Optimize for speed
        # -mcpu=cortex-m0plus     # Target ARM Cortex-M0+
        -mthumb                 # Use Thumb instruction set
        -ffunction-sections     # Place each function in its own section
        -fdata-sections         # Place each data item in its own section
        -fomit-frame-pointer    # Omit frame pointers
        -finline-functions      # Enable inlining
    )

    add_link_options(
        -Wl,--gc-sections       # Remove unused sections
        -flto                   # Link-Time Optimization
    )
endif()

pico_set_program_name(${FW_NAME} ${FW_NAME})
pico_set_program_version(${FW_NAME} ${FW_VERSION})

target_include_directories(${FW_NAME} PRIVATE 
    ${SRC}
    ${EXTERNAL_DIR}/libxsm3
)
target_compile_definitions(${FW_NAME} PRIVATE XSM3_NO_DEBUGGING=1 XSM3_EMBEDDED=1)

if(EN_RGB)
    pico_generate_pio_header(${FW_NAME} ${SRC}/Board/Pico_WS2812/WS2812.pio)
endif()
pico_generate_pio_header(${FW_NAME} ${SRC}/USBDevice/DeviceDriver/PS1PS2/psxSPI.pio)
pico_generate_pio_header(${FW_NAME} ${SRC}/USBDevice/DeviceDriver/GameCube/joybus.pio)
pico_generate_pio_header(${FW_NAME} ${SRC}/USBDevice/DeviceDriver/N64/n64send.pio)
pico_generate_pio_header(${FW_NAME} ${SRC}/USBHost/GPIOHost/psx_host/clock.pio)
pico_generate_pio_header(${FW_NAME} ${SRC}/USBHost/GPIOHost/joybus_host/controller.pio)
pico_generate_pio_header(${FW_NAME} ${SRC}/USBHost/GPIOHost/dreamcast_host/maple_in.pio)
pico_generate_pio_header(${FW_NAME} ${SRC}/USBHost/GPIOHost/dreamcast_host/maple_out.pio)

target_include_directories(${FW_NAME} PRIVATE ${SRC}/USBHost/GPIOHost/dreamcast_host)

include_directories(${INC_DIRS_BOARD})

if(EN_USB_HOST)
    add_subdirectory(${PICO_PIO_USB_PATH} ${CMAKE_BINARY_DIR}/Pico-PIO-USB)
endif()

if(EN_BLUETOOTH)
    add_subdirectory(${BLUEPAD32_ROOT}/src/components/bluepad32 libbluepad32)
    # Propagate to bluepad32 sources (e.g. DS4 parser): CYW43-specific link + setup path
    target_compile_definitions(bluepad32 PRIVATE OGXM_BLUEPAD32_PICO_W=1)
    target_include_directories(bluepad32 PRIVATE ${SRC})
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        target_compile_definitions(bluepad32 PRIVATE CONFIG_OGXM_DEBUG=1)
    endif()
endif()

add_subdirectory(${LIBFIXMATH_PATH} libfixmath)

target_link_libraries(${FW_NAME} PRIVATE ${LIBS_BOARD})

target_compile_definitions(libfixmath PRIVATE
    FIXMATH_FAST_SIN
    FIXMATH_NO_64BIT
    FIXMATH_NO_CACHE
    FIXMATH_NO_HARD_DIVISION
    FIXMATH_NO_OVERFLOW
    # FIXMATH_NO_ROUNDING
    # FIXMATH_OPTIMIZE_8BIT
)

if(OGXM_RETAIL STREQUAL "TRUE")
    set(EXE_FILENAME "${FW_NAME}-${FW_VERSION}-${OGXM_BOARD}${BUILD_STR}-Retail")
else()
    set(EXE_FILENAME "${FW_NAME}-${FW_VERSION}-${OGXM_BOARD}${BUILD_STR}")
endif()

# Output filename always reflects the mode: fixed driver name (XINPUT, PS3, ...) or "Multi" for combo mode
if(OGXM_FIXED_DRIVER)
    set(EXE_FILENAME "${EXE_FILENAME}-${OGXM_FIXED_DRIVER}")
    if(OGXM_FIXED_DRIVER_ALLOW_COMBOS)
        set(EXE_FILENAME "${EXE_FILENAME}-Combos")
    endif()
else()
    set(EXE_FILENAME "${EXE_FILENAME}-Multi")
endif()

if(OGXM_DIAG_BT_ONLY)
    set(EXE_FILENAME "${EXE_FILENAME}-BTOnly")
endif()

if(OGXM_HYBRID_ESP32_IMAGE)
    if(OGXM_HYBRID_AUTOMATIC_UPDATE)
        string(APPEND EXE_FILENAME "-AutoHybridInstaller")
    else()
        string(APPEND EXE_FILENAME "-HybridInstaller")
    endif()
endif()
set_target_properties(${FW_NAME} PROPERTIES OUTPUT_NAME ${EXE_FILENAME})

pico_add_extra_outputs(${FW_NAME})

# Reject images that would overwrite the settings / legacy / Bluetooth region.
add_custom_command(TARGET ${FW_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} "-DNM=${CMAKE_NM}" "-DELF=$<TARGET_FILE:${FW_NAME}>"
        "-DFLASH_BYTES=${OGXM_FLASH_BYTES}" -P "${CMAKE_CURRENT_LIST_DIR}/cmake/check_settings_flash.cmake"
    VERBATIM)

