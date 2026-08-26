target_include_directories(FirmwareCommonSource
INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_sources(FirmwareCommonSource 
INTERFACE 
    alConfig.h
    app_config.h
    FlashConfig.h
    FreeRTOSConfig.h
    PinMap.h
    RadioProtocolConfig.h
)