add_library(Cube INTERFACE)

target_sources(Cube INTERFACE
    ./Core/Src/main.c 
    ./Core/Src/stm32g4xx_it.c 
    ./Core/Src/stm32g4xx_hal_msp.c 
    ./Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_tim.c 
    ./Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_tim_ex.c 
    ./Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_pwr_ex.c 
    ./Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal.c 
    ./Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_rcc.c 
    ./Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_rcc_ex.c 
    ./Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_flash.c 
    ./Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_flash_ex.c 
    ./Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_flash_ramfunc.c 
    ./Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_gpio.c 
    ./Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_exti.c 
    ./Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_dma.c 
    ./Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_dma_ex.c 
    ./Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_pwr.c 
    ./Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_cortex.c 
    ./Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_uart.c 
    ./Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_uart_ex.c 
    ./Core/Src/system_stm32g4xx.c 
    ./Core/Src/app_freertos.c 

    ./Middlewares/Third_Party/FreeRTOS/Source/croutine.c 
    ./Middlewares/Third_Party/FreeRTOS/Source/event_groups.c 
    ./Middlewares/Third_Party/FreeRTOS/Source/list.c 
    ./Middlewares/Third_Party/FreeRTOS/Source/queue.c 
    ./Middlewares/Third_Party/FreeRTOS/Source/stream_buffer.c 
    ./Middlewares/Third_Party/FreeRTOS/Source/tasks.c 
    ./Middlewares/Third_Party/FreeRTOS/Source/timers.c 
    ./Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS/cmsis_os.c 
    ./Middlewares/Third_Party/FreeRTOS/Source/portable/MemMang/heap_4.c 
    ./Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F/port.c 
    ./Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_dac.c 
    ./Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_dac_ex.c 
    ./Core/Src/gpio.c 
    ./Core/Src/dac.c 
    ./Core/Src/tim.c 
    ./Core/Src/usart.c 
    ./Core/Src/dma.c
    ./startup_stm32g473xx.s
	./STM32G473VETx_FLASH.ld
)

target_include_directories(Cube INTERFACE 
    ./Core/Inc 
    ./Drivers/STM32G4xx_HAL_Driver/Inc 
    ./Drivers/STM32G4xx_HAL_Driver/Inc/Legacy 
    ./Middlewares/Third_Party/FreeRTOS/Source/include 
    ./Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS 
    ./Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F 
    ./Drivers/CMSIS/Device/ST/STM32G4xx/Include 
    ./Drivers/CMSIS/Include
)