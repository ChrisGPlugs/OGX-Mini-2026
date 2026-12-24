include(${CMAKE_CURRENT_SOURCE_DIR}/../../FWDefines.cmake)

idf_component_register( 
    SRCS    
        "main.c" 
        "main.cpp"
        "Board/board_api.cpp"
        "Board/ExtRgb.cpp"
        "BTManager/BTManager.cpp"
        "BTManager/BTManager_BP32.cpp"
        "BLEServer/BLEServer.cpp"
        "I2CDriver/I2CDriver.cpp"
        "UserSettings/UserSettings.cpp"
        "UserSettings/UserProfile.cpp"
        "UserSettings/TriggerSettings.cpp"
        "UserSettings/JoystickSettings.cpp"
    INCLUDE_DIRS 
        "."
    REQUIRES 
        bluepad32 
        btstack 
        driver 
        nvs_flash 
        libfixmath 
)

target_compile_definitions(${COMPONENT_LIB} PRIVATE
        FIRMWARE_NAME=\"${FW_NAME}\"
        FIRMWARE_VERSION=\"${FW_VERSION}\"
)

option(OGXM_DYNAMIGHT_DVD_DONGLE "DynaMight DVD dongle BT ESP32 firmware" OFF)
if(OGXM_DYNAMIGHT_DVD_DONGLE)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE OGXM_DYNAMIGHT_DVD_DONGLE=1)
endif()
