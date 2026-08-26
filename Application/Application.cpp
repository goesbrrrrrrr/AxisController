#include "Application.h"

#include <al.h>
#include <al/Driver/Dac/Stm32Dac.h>
#include <al/Driver/Thermistor/Thermistor.h>
#include <Stm32UART.h>
#include <TMC2209.h>
#include <dac.h>
#include <dma.h>
#include <stm32g4xx_hal_adc.h>
#include <stm32g4xx_hal_dma.h>
#include <stm32g4xx_hal_tim.h>
#include <tim.h>
#include <usart.h>

namespace SMC {
    using namespace al;

    static Application* application;

    Application::Application() :
        _led(&htim15, TIM_CHANNEL_1, 168'000'000, Driver::RgbLineDriverDmaEvent::OutputCompare),
        _axis(Axis::getInstance()) {
        application = this;
    }

    Application& Application::getInstance() {
        return *application;
    }

    void Application::run() {

        Threading::ThisThread::sleepForMs(100);

        auto& storageData = getCurrentStorageData();

        getAxisController().getLinearAccelerationConfig().hzPerSecond = storageData.accelerationHzPerSecond;
        getAxisController().getLinearAccelerationConfig().startSpeedHz = storageData.accelerationStartSpeedHz;
        getAxisController().keyboardSpeedHz = storageData.keyboardSpeedHz;

        for (int i = 0; i < AxisCount; i++) {
            _axis.getDriver(i)->enable();
            _axis.getDriver(i)->setCurrent(static_cast<float>(storageData.motorCurrentMilliamps[i]) / 1000.f, _axis.StepperMotorShuntR);
            _axis.getDriver(i)->setMicrostep(storageData.microstep[i]);
            _axis.getDriver(i)->disable();
        }

        auto keyboardProcessThread = new Threading::Thread("KeyboardProcess", 512, Threading::ThreadPriorities::Normal, [this](){
            _axis.keyboardProcess();
        });

        while (true) {
            _led.setColors({_color});
            Threading::ThisThread::sleepForMs(500);
            _led.setColors({Driver::LedColors::Black});
            Threading::ThisThread::sleepForMs(500);
            Threading::ThisThread::yield();
        }
    }

} // namespace SMC

