#pragma once
#include <al.h>
#include <al/Threading/Thread.h>

#include <al/Driver/Cpu/Cpu.h>
#include <al/Driver/Gpio/Gpio.h>
#include <al/Driver/LED/RgbLedLineDriver.h>
#include <al/Driver/LoadSwitch/LoadSwitches.h>

#include <Axis.h>
#include <PWMSequenceGenerator.h>
#include <StepDirController.h>
#include <Stm32UART.h>
#include <Stm32VoltageSensor.h>
#include <TMC2209.h>
#include <TimerCounter.h>

#include <al/Driver/Gpio/ShiftRegisterLine/ShiftRegisterLine.h>

#include "StorageData.h"
#include "config/FlashConfig.h"

#include <stm32g4xx_hal_tim.h>

namespace SMC {
    using namespace al;

    class Application {

    public:
        Application();
        static Application& getInstance();

        void run();

        StorageData& getCurrentStorageData() { return _storageData; }

        Axis& getAxisController() {
            return _axis;
        }

        static constexpr uint32_t AxisCount = 2;
        static constexpr uint32_t EndstopCount = 4;

    private:
        StorageData _storageData{};
        Driver::RgbLineDriver<1, Driver::Ws2812Description> _led;
        Axis& _axis;
        Driver::LedColors::Color<uint8_t> _color{Driver::LedColors::Green};
    };
} // namespace SMC
