#pragma once

#include <al.h>
#include <al/Driver/Gpio/IPin.h>
#include <al/Driver/LoadSwitch/Mosfet.h>
#include <PWMSequenceGenerator.h>
#include <TimerCounter.h>

#include <cmath>

namespace SMC {
    using namespace al;

    template <uint32_t BufferLength = 1000>
    class StepDirController {
    public:
        StepDirController(PWMSequenceGenerator& generator, Driver::LoadSwitch::Mosfet& dirPin, TimerCounter<>& counter, uint32_t timerFrequency = 168'000'000) :
            _generator(generator),
            _dirPin(dirPin),
            _counter(counter),
            _timerFrequency(timerFrequency) {
            _counter.registerCallback([this]() {
                _generator.stop();
                _currentAction = Action::Idle;
            });
            _currentAction = Action::Idle;
        };

        bool setAcceleration(uint32_t initialFreqHz, uint32_t hzPerSecond) {
            if (isMoving() || _isTargeted) {
                return false;
            }
            _accelerationStartFreq = initialFreqHz;
            _acceleration = hzPerSecond;
            return true;
        };

        bool isMoving() {
            return _currentAction != Action::Idle;
        }

        bool stop() {
            _currentAction = _currentAction == Action::Idle ? Action::Idle : Action::Deceleration;
            _constantSpeed = false;
            return true;
        }

        bool start() {
            if (!_isTargeted) {
                return true;
            }
            _isTargeted = false;
            bool result = true;
            result &= _counter.start();
            result &= _dirPin.setMode(_direction ? Driver::LoadSwitch::Mosfet::Mode::Enable : Driver::LoadSwitch::Mosfet::Mode::Disable);
            result &= _generator.playSequence(&timerPeriod[0], &timerCompare[0], BufferTotalLength);
            return result;
        }

        bool spin(uint32_t freqHz, bool direction) {
            if (isMoving()) {
                return false;
            }
            bool result = true;
            _constantSpeed = true;
            result &= prepare(freqHz, 0, direction);
            result &= _dirPin.setMode(_direction ? Driver::LoadSwitch::Mosfet::Mode::Enable : Driver::LoadSwitch::Mosfet::Mode::Disable);
            _counter.resetTarget();
            result &= _counter.start();
            result &= _generator.playSequence(&timerPeriod[0], &timerCompare[0], BufferTotalLength);
            return result;
        }

        bool prepare(uint32_t freqHz, uint32_t impulsesCount, bool direction) {
            if (_constantSpeed) {
                impulsesCount = std::numeric_limits<uint32_t>::max();
            }
            if (isMoving()) {
                return false;
            }

            _isTargeted = true;

            _direction = direction;

            _targetFreq = freqHz;
            _currentFreq = _targetFreq;

            _impulsesTarget = impulsesCount;
            _impulsesDone = 0;
            _bufferIndex = 0;
            _accelerationRampLength = 0;

            _counter.setTarget(_impulsesTarget);

            if (!fillBufferWithLinearRampUp(0, BufferTotalLength, _accelerationStartFreq)) {
                _currentAction = Action::Acceleration;
            } else {
                if (!fillBufferWithCostantSpeed(_bufferIndex, BufferTotalLength)) {
                    _currentAction = Action::EndOfAcceleration;
                } else {
                    if (!fillBufferWithLinearRampDown(_bufferIndex, BufferTotalLength)) {
                        _currentAction = Action::Deceleration;
                    } else {
                        _currentAction = Action::StopOnComplete;
                    }
                }
            }
            return true;
        };

        void clear(){
            _isTargeted = false;
            _generator.stop();
            _currentAction = Action::Idle;
        }

        void onCallbackHalfComplete(TIM_HandleTypeDef* htim) {
            if (!_generator.isSameTimer(htim) || _currentAction == Action::StopOnComplete) {
                return;
            }
            _bufferIndex = 0;
            if (_constantSpeed) {
                _impulsesDone = 0;
            }
            if (_currentAction == Action::Acceleration) {
                if (fillBufferWithLinearRampUp(0, BufferTotalLength / 2, _currentFreq)) {
                    if (fillBufferWithCostantSpeed(_bufferIndex, BufferTotalLength / 2)) {
                        if (fillBufferWithLinearRampDown(_bufferIndex, BufferTotalLength / 2)) {
                            _currentAction = Action::StopOnHalfComplete;
                        } else {
                            _currentAction = Action::Deceleration;
                        }
                    } else {
                        _currentAction = Action::ConstantSpeed;
                    }
                } else {
                    _currentAction = Action::Acceleration;
                }
            } else if (_currentAction == Action::EndOfAcceleration) {
                if (fillBufferWithCostantSpeed(0, BufferTotalLength / 2)) {
                    if (fillBufferWithLinearRampDown(_bufferIndex, BufferTotalLength / 2)) {
                        _currentAction = Action::StopOnHalfComplete;
                    } else {
                        _currentAction = Action::Deceleration;
                    }
                } else {
                    _currentAction = Action::ConstantSpeed;
                }
            } else if (_currentAction == Action::ConstantSpeed) {
                if ((BufferTotalLength / 2) > (_impulsesTarget - _impulsesDone - _accelerationRampLength)) {
                    fillBufferWithCostantSpeed(0, BufferTotalLength / 2);
                    if (fillBufferWithLinearRampDown(_bufferIndex, BufferTotalLength / 2)) {
                        _currentAction = Action::StopOnHalfComplete;
                    } else {
                        _currentAction = Action::Deceleration;
                    }
                } else {
                    _impulsesDone += BufferTotalLength / 2;
                    _currentAction = Action::ConstantSpeed;
                }
            } else if (_currentAction == Action::Deceleration) {
                if (fillBufferWithLinearRampDown(0, BufferTotalLength / 2)) {
                    _currentAction = Action::StopOnHalfComplete;
                } else {
                    _currentAction = Action::Deceleration;
                }
            } else if (_currentAction == Action::StopOnHalfComplete) {
                _currentAction = Action::Idle;
                _generator.stop();
            } 
            // else if (_currentAction == Action::StopOnComplete) {
            //     for (uint8_t i = 0; i < 300; i++) {
            //         timerCompare[i] = 0;
            //     }
            // }
        }

        void onCallbackComplete(TIM_HandleTypeDef* htim) {
            if (!_generator.isSameTimer(htim) || _currentAction == Action::StopOnHalfComplete) {
                return;
            }
            _bufferIndex = 0;
            if (_constantSpeed) {
                _impulsesDone = 0;
            }
            if (_currentAction == Action::Acceleration) {
                if (fillBufferWithLinearRampUp(BufferTotalLength / 2, BufferTotalLength, _currentFreq)) {
                    if (fillBufferWithCostantSpeed(_bufferIndex, BufferTotalLength)) {
                        if (fillBufferWithLinearRampDown(_bufferIndex, BufferTotalLength)) {
                            _currentAction = Action::StopOnComplete;
                        } else {
                            _currentAction = Action::Deceleration;
                        }
                    } else {
                        _currentAction = Action::ConstantSpeed;
                    }
                } else {
                    _currentAction = Action::Acceleration;
                }
            } else if (_currentAction == Action::EndOfAcceleration) {
                if (fillBufferWithCostantSpeed(BufferTotalLength / 2, BufferTotalLength)) {
                    if (fillBufferWithLinearRampDown(_bufferIndex, BufferTotalLength)) {
                        _currentAction = Action::StopOnComplete;
                    } else {
                        _currentAction = Action::Deceleration;
                    }
                } else {
                    _currentAction = Action::ConstantSpeed;
                }
            } else if (_currentAction == Action::ConstantSpeed) {
                if (BufferTotalLength / 2 > _impulsesTarget - _impulsesDone - _accelerationRampLength) {
                    fillBufferWithCostantSpeed(BufferTotalLength / 2, BufferTotalLength);
                    if (fillBufferWithLinearRampDown(_bufferIndex, BufferTotalLength)) {
                        _currentAction = Action::StopOnComplete;
                    } else {
                        _currentAction = Action::Deceleration;
                    }
                } else {
                    _impulsesDone += BufferTotalLength / 2;
                    _currentAction = Action::ConstantSpeed;
                }
            } else if (_currentAction == Action::Deceleration) {
                if (fillBufferWithLinearRampDown(BufferTotalLength / 2, BufferTotalLength)) {
                    _currentAction = Action::StopOnComplete;
                } else {
                    _currentAction = Action::Deceleration;
                }
            } else if (_currentAction == Action::StopOnComplete) {
                _currentAction = Action::Idle;
                _generator.stop();
            } 
            // else if (_currentAction == Action::StopOnHalfComplete) {
            //     for (uint8_t i = 0; i < 300; i++) {
            //         timerCompare[i + BufferTotalLength / 2] = 0;
            //     }
            // }
        }

    private:
        uint32_t freqToTicks(uint32_t freq) {
            return _timerFrequency / freq - 1;
        }
        uint32_t ticksToFreq(uint32_t ticks) {
            return static_cast<uint32_t>(static_cast<float>(ticks) / 168.f * 1000000.f);
        }

        bool fillBufferWithLinearRampUp(uint32_t from, uint32_t to, uint32_t currentFreq) {
            alAssert(to <= BufferTotalLength && from < BufferTotalLength);
            _currentFreq = currentFreq;

            float delta = 0;

            for (_bufferIndex = from; _bufferIndex < to; _bufferIndex++) {
                if (_impulsesDone >= _impulsesTarget - _accelerationRampLength) {
                    return true;
                } else if (_currentFreq > _targetFreq) {
                    _currentFreq = _targetFreq;
                    return true;
                } else {

                    // _accelerationBuffer += timerPeriod[_bufferIndex - 1] * _acceleration / _timerFrequency;
                    // _currentFreq += _accelerationBuffer/AccelerationScale;
                    // _accelerationBuffer %= AccelerationScale;
                    timerPeriod[_bufferIndex] = freqToTicks(_currentFreq);
                    timerCompare[_bufferIndex] = timerPeriod[_bufferIndex] / 2;

                    delta += 1.f / static_cast<float>(_currentFreq) * static_cast<float>(_acceleration);

                    if (delta > 1.f) {
                        _currentFreq += static_cast<uint32_t>(delta);
                        delta -= std::floor(delta);
                    }
                }
                _impulsesDone++;
                _accelerationRampLength++;
            }
            return false;
        }

        bool fillBufferWithCostantSpeed(uint32_t from, uint32_t to) {
            alAssert(to <= BufferTotalLength && from < BufferTotalLength);
            _currentFreq = _targetFreq;
            for (_bufferIndex = from; _bufferIndex < to; _bufferIndex++) {
                if (_impulsesDone >= _impulsesTarget - _accelerationRampLength) {
                    return true;
                }
                timerPeriod[_bufferIndex] = freqToTicks(_currentFreq);
                timerCompare[_bufferIndex] = timerPeriod[_bufferIndex] / 2;
                _impulsesDone++;
            }
            return false;
        }

        bool fillBufferWithLinearRampDown(uint32_t from, uint32_t to) {
            alAssert(to <= BufferTotalLength && from < BufferTotalLength);

            float delta = 0;

            for (_bufferIndex = from; _bufferIndex < to; _bufferIndex++) {
                if (_impulsesDone >= _impulsesTarget - 1 || _currentFreq < _accelerationStartFreq) {
                    for (; _bufferIndex < to; _bufferIndex++) {
                        timerPeriod[_bufferIndex] = 1;
                        timerCompare[_bufferIndex] = std::numeric_limits<uint32_t>::max();
                    }
                    return true;
                } else {

                    // _accelerationBuffer += timerPeriod[_bufferIndex - 1] * _acceleration / _timerFrequency;
                    // _currentFreq += _accelerationBuffer/AccelerationScale;
                    // _accelerationBuffer %= AccelerationScale;

                    delta += 1.f / static_cast<float>(_currentFreq) * static_cast<float>(_acceleration);

                    if (delta > 1.f) {
                        _currentFreq -= static_cast<uint32_t>(delta);
                        delta -= std::floor(delta);
                    }
                    timerPeriod[_bufferIndex] = freqToTicks(_currentFreq);
                    timerCompare[_bufferIndex] = timerPeriod[_bufferIndex] / 2;
                }
                _impulsesDone++;
            }
            return false;
        }

        enum class Action {
            Acceleration = 0,
            EndOfAcceleration,
            ConstantSpeed,
            EndOfConstantSpeed,
            Deceleration,
            StopOnHalfComplete,
            StopOnComplete,
            FreeWheel,
            Stop,
            Idle
        };
        Action _currentAction;

        static constexpr uint32_t BufferError = 1;
        static constexpr uint32_t BufferTotalLength = BufferLength + BufferError;
        static constexpr uint32_t AccelerationScale = 100;

        PWMSequenceGenerator& _generator;
        Driver::LoadSwitch::Mosfet& _dirPin;
        TimerCounter<>& _counter;
        uint32_t _timerFrequency;
        uint32_t _accelerationStartFreq = 50;
        uint32_t _acceleration = 500;
        uint32_t _accelerationRampLength = 0;
        uint32_t _accelerationBuffer;
        uint32_t _bufferIndex = 0;
        uint32_t _impulsesDone = 0;
        uint32_t _impulsesTarget = 0;
        uint32_t _currentFreq = 0;
        uint32_t _targetFreq = 0;

        bool _direction = false;
        bool _isTargeted = false;
        bool _constantSpeed = false;

        std::array<uint32_t, BufferTotalLength> timerPeriod;
        std::array<uint32_t, BufferTotalLength> timerCompare;
    };
} // namespace SMC