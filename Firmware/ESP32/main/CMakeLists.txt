include("${CMAKE_CURRENT_LIST_DIR}/../../FWDefines.cmake")

idf_component_register( 
    SRCS    
        "main.c" 
        "main.cpp"
        "Board/board_api.cpp"
        "Board/ExtRgb.cpp"
        "BTManager/BTManager.cpp"
        "BTManager/BTManager_BP32.cpp"
        "BTManager/HybridDiagnostics.cpp"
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
        esp_timer
        libfixmath 
)

target_compile_definitions(${COMPONENT_LIB} PRIVATE
        FIRMWARE_NAME=\"${FW_NAME}\"
        FIRMWARE_VERSION=\"${FW_VERSION}\"
)

option(OGXM_DYNAMIGHT_DVD_DONGLE "DynaMight DVD dongle BT ESP32 firmware" OFF)
if(OGXM_DYNAMIGHT_DVD_DONGLE)
    execute_process(COMMAND git rev-parse --verify HEAD WORKING_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}"
        OUTPUT_VARIABLE OGXM_ESP_COMMIT OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET RESULT_VARIABLE OGXM_ESP_GIT_RC)
    string(LENGTH "${OGXM_ESP_COMMIT}" OGXM_ESP_COMMIT_LEN)
    if(NOT OGXM_ESP_GIT_RC EQUAL 0 OR NOT OGXM_ESP_COMMIT_LEN EQUAL 40 OR NOT OGXM_ESP_COMMIT MATCHES "^[0-9a-f]+$")
        set(OGXM_ESP_COMMIT "unknown")
    endif()
    target_include_directories(${COMPONENT_LIB} PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../../Common")
    target_compile_definitions(${COMPONENT_LIB} PRIVATE OGXM_DYNAMIGHT_DVD_DONGLE=1 OGXM_ESP_BUILD_COMMIT="${OGXM_ESP_COMMIT}")
endif()
