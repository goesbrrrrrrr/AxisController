#pragma once
#include <al.h>
#include <al/Debug/Debug.h>
#include <al/Driver/Gpio/Gpio.h>
#include <al/Driver/Gpio/McuPin.h>
#include <al/Driver/LoadSwitch/MosfetN.h>
#include <al/Threading/Semaphore.h>
#include <al/Threading/Thread.h>
#include <PWMSequenceGenerator.h>
#include <StepDirController.h>
#include <Stm32UART.h>
#include <TMC2209.h>
#include <TimerCounter.h>
#include <array>
#include <bitset>
#include <cstdint>

#include <stm32g4xx_hal.h>
#include <stm32g4xx_hal_tim.h>

namespace SMC {
    using namespace al;

    class Axis {
    public:
        struct LinearAccelerationDescription {
            uint32_t hzPerSecond;
            uint32_t startSpeedHz;
        };

        static Axis& getInstance();

        Axis();

        bool init();

        TMC2209* getDriver(std::size_t index);

        bool prepareMotors(uint32_t axisIndex, uint32_t speedHz, uint32_t msteps, bool direction);

        bool start();

        bool moveWithConstantSpeed(uint32_t axisIndex, uint32_t speedHz, bool direction);

        bool moveToEndstop(uint32_t axisIndex, uint32_t speedHz, bool direction, uint32_t endstopIndex, bool isActiveHigh);

        bool stop(uint32_t axisIndex);

        bool emergencyStop(uint32_t axisIndex = AxisCount);

        bool isMoving(uint32_t axisIndex);

        bool isDriverFaulted(uint32_t axisIndex);

        bool disableMotors();

        bool setAcceleration(uint32_t startSpeedHz, uint32_t accelerationHzPerSec);

        uint32_t getStepsCount(uint32_t axisIndex);

        LinearAccelerationDescription& getLinearAccelerationConfig() { return _linearAcceleration; }

        void keyboardProcess() {
            while (true) {
                if (_keyboardProcessRun) {
                    for (uint8_t i = 1; i < _keyboardBtn.size() + 1; i++) {
                        if (i == _keyboardBtn.size()) {
                            for (uint8_t i = 0; i < AxisCount; i++) {
                                stop(i);
                            }
                        } else if (!_keyboardBtn[i].read()) {
                            moveFromKeyboard(i);
                            break;
                        }
                    }
                } else {
                    while (_keyboardProcessWait.take(100)) {
                    }
                }
                Threading::ThisThread::sleepForMs(1);
                Threading::ThisThread::yield();
            }
        }

        void
        setKeyboardProcessRunMode(bool run) {
            _keyboardProcessRun = run;
            if (run) {
                _keyboardProcessWait.give();
            }
        }

    public:
        void onPeriodElapsedHalfCompleteCallback(TIM_HandleTypeDef* htim);
        void onPeriodElapsedCallback(TIM_HandleTypeDef* htim);
        void onOCCallback(TIM_HandleTypeDef* htim);
        void onGpioExtiCallback(uint16_t pin);

    public:
        static constexpr uint32_t AxisCount = 2;
        static constexpr uint32_t BufferLength = 1000;
        static constexpr uint32_t EndstopCount = 4;
        static constexpr float StepperMotorShuntR = 0.1f;

    private:
        std::array<int32_t, AxisCount> _position;
        std::array<bool, AxisCount> _direction;

        LinearAccelerationDescription _linearAcceleration{1000, 1000};

    private:
        std::array<Driver::Gpio::McuPin, AxisCount> _driverEnablePin{{{{DRV_EN_A_GPIO_Port, DRV_EN_A_Pin}}, {{DRV_EN_B_GPIO_Port, DRV_EN_B_Pin}}}};
        std::array<Driver::Gpio::McuPin, AxisCount> _driverDiagPin{{{{DIAG_A_GPIO_Port, DIAG_A_Pin}}, {{DIAG_B_GPIO_Port, DIAG_B_Pin}}}};
        std::array<Driver::Gpio::McuPin, AxisCount> _driverIndexPin{{{{INDEX_A_GPIO_Port, INDEX_A_Pin}}, {{INDEX_B_GPIO_Port, INDEX_B_Pin}}}};
        std::array<Driver::Gpio::McuPin, AxisCount> _driverClkPin{{{{CLK_A_GPIO_Port, CLK_A_Pin}}, {{CLK_B_GPIO_Port, CLK_B_Pin}}}};
        std::array<Driver::Gpio::McuPin, AxisCount> _driverStbyPin{{{{STBY_A_GPIO_Port, STBY_A_Pin}}, {{STBY_B_GPIO_Port, STBY_B_Pin}}}};

        std::array<Stm32SingleWireUart, AxisCount> _driverUart{{{{&huart2}}, {{&huart3}}}};
        std::array<TMC2209, AxisCount> _driver{{{_driverUart[0], _driverEnablePin[0]}, {_driverUart[1], _driverEnablePin[1], 115200, TMC2209::TMCAddress::ADDRESS_1}}};

    public:
        uint32_t keyboardSpeedHz = 1000;

    private:
        std::array<Driver::Gpio::McuPin, 5> _keyboardBtn{{
            {{CTRL_IN1_GPIO_Port, CTRL_IN1_Pin}},
            {{CTRL_IN2_GPIO_Port, CTRL_IN2_Pin}},
            {{CTRL_IN3_GPIO_Port, CTRL_IN3_Pin}},
            {{CTRL_IN4_GPIO_Port, CTRL_IN4_Pin}},
            {{CTRL_IN5_GPIO_Port, CTRL_IN5_Pin}},
        }};
        std::array<Driver::Gpio::McuPin, 2> _keyboardLed{{
            {{CTRL_GREEN_GPIO_Port, CTRL_GREEN_Pin}},
            {{CTRL_RED_GPIO_Port, CTRL_RED_Pin}},
        }};

        bool _keyboardProcessRun = true;
        Threading::BinarySemaphore _keyboardProcessWait;

        bool moveFromKeyboard(uint8_t i) {
            uint8_t axis;
            bool direction;
            if (i == 2 || i == 3) {
                axis = 0;
            } else {
                axis = 1;
            }
            direction = (i <= 2);
            return moveWithConstantSpeed(axis, keyboardSpeedHz, direction);
        }

    private:
        std::array<PWMSequenceGenerator, AxisCount> _generator{{{&htim5, TIM_CHANNEL_2}, {&htim2, TIM_CHANNEL_4}}};
        std::array<TimerCounter<>, AxisCount> _counter{{{&htim20, TIM_CHANNEL_1}, {&htim4, TIM_CHANNEL_1}}};
        std::array<Driver::LoadSwitch::MosfetN, AxisCount> _dirSwitch{{Driver::LoadSwitch::MosfetN({DIR_A_GPIO_Port, DIR_A_Pin}),
            Driver::LoadSwitch::MosfetN({DIR_B_GPIO_Port, DIR_B_Pin})}};
        Driver::Gpio::McuPin _timerSync{{TIMER_SYNC_OUT_GPIO_Port, TIMER_SYNC_OUT_Pin}};
        std::array<StepDirController<BufferLength>, AxisCount> _controller{{{_generator[0], _dirSwitch[0], _counter[0]}, {_generator[1], _dirSwitch[1], _counter[1]}}};

    private:
        Driver::Gpio::Pin::ID _dmaSyncOutPin{TIMER_SYNC_OUT_GPIO_Port, TIMER_SYNC_OUT_Pin};
        Driver::Gpio::Pin::ID _dmaSyncInPin{TIMER_SYNC_IN_GPIO_Port, TIMER_SYNC_IN_Pin};

        std::array<Driver::Gpio::Pin::ID, AxisCount> _enableDcDc{{{DCDC1_ENABLE_GPIO_Port, DCDC1_ENABLE_Pin}, {DCDC2_ENABLE_GPIO_Port, DCDC2_ENABLE_Pin}}};
        std::array<Driver::Gpio::Pin::ID, 3> _pdTriggerConfPins{{{PD_CFG1_GPIO_Port, PD_CFG1_Pin}, {PD_CFG2_GPIO_Port, PD_CFG2_Pin}, {PD_CFG3_GPIO_Port, PD_CFG3_Pin}}};
        std::bitset<3> _pdBits{0b100};

        struct Endstop {
            Endstop(Driver::Gpio::Pin::ID id, IRQn_Type extiLine) :
                line(id),
                axisIndex(0),
                enabled(false),
                irqn(extiLine) {};
            Driver::Gpio::Pin::ID line;
            std::size_t axisIndex;
            bool enabled;
            IRQn_Type irqn;
        };

        std::array<Endstop, EndstopCount> _endstops{
            {
                {{SW1_GPIO_Port, SW1_Pin}, EXTI15_10_IRQn},
                {{SW2_GPIO_Port, SW2_Pin}, EXTI15_10_IRQn},
                {{SW3_GPIO_Port, SW3_Pin}, EXTI15_10_IRQn},
                {{SW4_GPIO_Port, SW4_Pin}, EXTI4_IRQn},
            }};
    };
} // namespace SMC