target_include_directories(FirmwareCommonSource
INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_sources(FirmwareCommonSource 
INTERFACE 
	Application.cpp
	Application.h
	main.cpp
	Stm32VoltageSensor.h
	StorageData.h
	TMC2209.h
	TMC2209.cpp
	Stm32UART.h
	UART.h
	PWMSequenceGenerator.h
	StepDirController.h
	TimerCounter.h
	Axis.h
	Axis.cpp
)

add_subdirectory(config)
add_subdirectory(Cube)