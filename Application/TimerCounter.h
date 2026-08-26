#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <stdexcept>
#include <tim.h>

namespace SMC {
    template <typename CounterType = uint16_t>
    class TimerCounter {
    public:
        TimerCounter(TIM_HandleTypeDef* htim, uint32_t channel) :
            _htim(htim),
            _channel(channel) {
            switch (_channel) {
                case TIM_CHANNEL_1:
                    _ccrRegister = (uint32_t*)&_htim->Instance->CCR1;
                    break;
                case TIM_CHANNEL_2:
                    _ccrRegister = (uint32_t*)&_htim->Instance->CCR2;
                    break;
                case TIM_CHANNEL_3:
                    _ccrRegister = (uint32_t*)&_htim->Instance->CCR3;
                    break;
                case TIM_CHANNEL_4:
                    _ccrRegister = (uint32_t*)&_htim->Instance->CCR4;
                    break;
                default:
                    alAssert(false, "Invalid timer channel.");
                    break;
            }
        }
        bool start() {
            _htim->Instance->CNT = 0;
            _firstUpd = true;
            bool result = HAL_TIM_Base_Start_IT(_htim) == HAL_OK;
            result &= HAL_TIM_OC_Start_IT(_htim, _channel) == HAL_OK;
            return result;
        }
        bool stop() {
            bool result = HAL_TIM_Base_Stop_IT(_htim) == HAL_OK;
            result &= HAL_TIM_OC_Stop_IT(_htim, _channel) == HAL_OK;
            return result;
        }
        void registerCallback(std::function<void()> callback) {
            _callback = callback;
        }
        void setTarget(uint32_t target) {
            _targeted = true;
            _targetCountHi = target / std::numeric_limits<CounterType>::max();
            _countLo = target % std::numeric_limits<CounterType>::max();
            _countHi = 0;
            if (_targetCountHi == 0) {
                *_ccrRegister = _countLo;
            } else {
                *_ccrRegister = 0;
            }
        }
        void resetTarget() {
            _targeted = false;
        }
        uint32_t getCount() {
            return (_countHi * std::numeric_limits<CounterType>::max()) + _htim->Instance->CNT;
        }

        void onUpdateEvent(TIM_HandleTypeDef* htim) {
            if (htim->Instance == _htim->Instance) {
                if(TIM5->CNT==0){
                    return;
                }
                _countHi++;
                if (_targeted) {
                    if (_countHi == _targetCountHi) {
                        *_ccrRegister = _countLo;
                    } else {
                        *_ccrRegister = 0;
                    }
                }
            }
        }

        void onOutputCompareEvent(TIM_HandleTypeDef* htim) {
            if (htim->Instance == _htim->Instance && _targeted) {
                if (_callback) {
                    //_callback();
                }
                stop();
            }
        }

    private:
        TIM_HandleTypeDef* _htim;
        uint32_t* _ccrRegister;
        uint32_t _channel;
        std::function<void()> _callback;

        bool _targeted = false;
        bool _firstUpd = false;
        CounterType _countLo = 0;
        uint32_t _countHi = 0;
        uint32_t _targetCountHi = 0;
    };
} // namespace SMC