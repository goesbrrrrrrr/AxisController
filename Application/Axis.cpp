#include "Axis.h"

#include <cmath>

namespace SMC {
    using namespace al;

    Axis* instance = nullptr;
    Axis::Axis() {
        instance = this;
    }
    Axis& Axis::getInstance() {
        return *instance;
    }

    bool Axis::init() {
        bool result = true;
        for (std::size_t i = 0; i < AxisCount; i++) {
            result &= _driverClkPin[i].reset();
            result &= _driverStbyPin[i].reset();
            result &= _driver[i].initialize();
            result &= _driver[i].setCurrent(1.0f, StepperMotorShuntR);
            result &= _driver[i].setMicrostep(TMC2209::MicrostepResolution::MRES_016);
            Driver::Gpio::Pin::configureOutput(_enableDcDc[i]);
            Driver::Gpio::Pin::set(_enableDcDc[i]);
        }

        for (uint8_t i=0;i<_pdTriggerConfPins.size();i++) {
            Driver::Gpio::Pin::reset(_pdTriggerConfPins[i]);
            Driver::Gpio::Pin::configureOutput(_pdTriggerConfPins[i]);
            if(_pdBits[i]){
                Driver::Gpio::Pin::set(_pdTriggerConfPins[i]);
            }
        }

        return result;
    }

    TMC2209* Axis::getDriver(std::size_t index) {
        alAssert(index < AxisCount);
        return &_driver[index];
    }

    bool Axis::disableMotors() {
        bool result = true;
        for (uint32_t i = 0; i < AxisCount; i++) {
            result &= _driver[i].disable();
        }
        return result;
    }

    bool Axis::setAcceleration(uint32_t startSpeedHz, uint32_t accelerationHzPerSec) {
        bool result = true;
        for (uint32_t i = 0; i < AxisCount; i++) {
            result &= _controller[i].setAcceleration(startSpeedHz, accelerationHzPerSec);
        }
        return result;
    }

    bool Axis::prepareMotors(uint32_t axisIndex, uint32_t speedHz, uint32_t msteps, bool direction) {
        alAssert(axisIndex < AxisCount);
        if (isMoving(axisIndex)) {
            return false;
        }
        _controller[axisIndex].setAcceleration(_linearAcceleration.startSpeedHz, _linearAcceleration.hzPerSecond);
        return _controller[axisIndex].prepare(speedHz, msteps, _direction[axisIndex]);
    }

    bool Axis::stop(uint32_t axisIndex) {
        alAssert(axisIndex < AxisCount);
        return _controller[axisIndex].stop();
    }

    bool Axis::emergencyStop(uint32_t axisIndex) {
        alAssert(axisIndex <= AxisCount);
        bool result = true;
        if (axisIndex == AxisCount) {
            for (std::size_t i = 0; i < AxisCount; i++) {
                result &= getDriver(i)->disable();
                _controller[i].clear();
            }
        } else {
            result &= getDriver(axisIndex)->disable();
            _controller[axisIndex].clear();
        }
        return result;
    }

    bool Axis::start() {
        bool result = true;
        for (uint8_t i = 0; i < 1; i++) {
            result &= _driver[i].enable();
            result &= _controller[i].start();
        }
        result &= _timerSync.toggle();
        return result;
    }

    bool Axis::moveWithConstantSpeed(uint32_t axisIndex, uint32_t speedHz, bool direction) {
        alAssert(axisIndex < AxisCount);
        bool result = true;
        for (uint8_t i = 0; i < AxisCount; i++) {
            result &= _driver[i].enable();
        }
        result &= _controller[axisIndex].setAcceleration(_linearAcceleration.startSpeedHz, _linearAcceleration.hzPerSecond);
        result &= _controller.at(axisIndex).spin(speedHz, direction);
        result &= _timerSync.toggle();
        return result;
    }

    bool Axis::moveToEndstop(uint32_t axisIndex, uint32_t speedHz, bool direction, uint32_t endstopIndex, bool isActiveHigh) {
        alAssert(endstopIndex < EndstopCount && axisIndex < AxisCount);

        HAL_NVIC_DisableIRQ(_endstops[endstopIndex].irqn);

        GPIO_InitTypeDef GPIO_InitStruct = {0};
        GPIO_InitStruct.Pin = _endstops[endstopIndex].line.pin;
        GPIO_InitStruct.Mode = isActiveHigh ? GPIO_MODE_IT_FALLING : GPIO_MODE_IT_RISING;
        GPIO_InitStruct.Pull = GPIO_PULLUP;
        HAL_GPIO_Init(_endstops[endstopIndex].line.getPort(), &GPIO_InitStruct);

        HAL_NVIC_SetPriority(_endstops[endstopIndex].irqn, 0, 0);
        HAL_NVIC_EnableIRQ(_endstops[endstopIndex].irqn);

        _endstops[endstopIndex].enabled=true;
        _endstops[endstopIndex].axisIndex=axisIndex;

        return moveWithConstantSpeed(axisIndex, speedHz, direction);
    }

    bool Axis::isMoving(uint32_t axisIndex) {
        alAssert(axisIndex < AxisCount);
        return _controller[axisIndex].isMoving();
    }

    bool Axis::isDriverFaulted(uint32_t axisIndex){
        alAssert(axisIndex < AxisCount);
        return _driverDiagPin[axisIndex].read();
    }

    uint32_t Axis::getStepsCount(uint32_t axisIndex) {
        alAssert(axisIndex < AxisCount);
        return _counter[axisIndex].getCount();
    }

    void Axis::onPeriodElapsedHalfCompleteCallback(TIM_HandleTypeDef* htim) {
        for (uint32_t i = 0; i < AxisCount; i++) {
            _controller[i].onCallbackHalfComplete(htim);
        }
    }

    void Axis::onPeriodElapsedCallback(TIM_HandleTypeDef* htim) {
        for (uint32_t i = 0; i < AxisCount; i++) {
            _controller[i].onCallbackComplete(htim);
            _counter[i].onUpdateEvent(htim);
        }
    }

    void Axis::onOCCallback(TIM_HandleTypeDef* htim) {
        for (uint32_t i = 0; i < AxisCount; i++) {
            _counter[i].onOutputCompareEvent(htim);
        }
    }

    void Axis::onGpioExtiCallback(uint16_t pin) {
        for (uint16_t i = 0; i < EndstopCount; i++) {
            if (_endstops[i].line.pin == pin) {
                if (_endstops[i].enabled) {
                    emergencyStop(_endstops[i].axisIndex);
                    getDriver(_endstops[i].axisIndex)->enable();
                    _endstops[i].enabled = false;
                }
                return;
            }
        }
    }
} // namespace SMC

using namespace SMC;

void HAL_TIM_PWM_PulseFinishedCallback(TIM_HandleTypeDef* htim) {
    Axis::getInstance().onPeriodElapsedCallback(htim);
}

void HAL_TIM_PWM_PulseFinishedHalfCpltCallback(TIM_HandleTypeDef* htim) {
    Axis::getInstance().onPeriodElapsedHalfCompleteCallback(htim);
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
    Axis::getInstance().onGpioExtiCallback(GPIO_Pin);
}
