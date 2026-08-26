#pragma once

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <tim.h>

#include <al/Debug/Debug.h>

namespace SMC {
    class PWMSequenceGenerator {
    public:
        PWMSequenceGenerator(TIM_HandleTypeDef* htim, uint32_t channel) : _htim(htim), _channel(channel) {
        }

        bool playSequence(uint32_t* timerPeriods, uint32_t* timerCompares, std::size_t length) {
            bool result = true;
            if(length == 0){
                return true;
            }
            switch (_channel) {
                case TIM_CHANNEL_1:
                    _htim->Instance->CCR1 = _htim->Instance->ARR;
                    break;
                case TIM_CHANNEL_2:
                    _htim->Instance->CCR2 = _htim->Instance->ARR;
                    break;
                case TIM_CHANNEL_3:
                    _htim->Instance->CCR3 = _htim->Instance->ARR;
                    break;
                case TIM_CHANNEL_4:
                    _htim->Instance->CCR4 = _htim->Instance->ARR;
                    break;
            }
            _impulsesTransmitted = 0;
            _dataLength = length;
            if (_htim->State != HAL_TIM_STATE_READY) {
                return false;
            }

            _htim->Instance->ARR = timerPeriods[0];
            _htim->Instance->CCR2 = timerCompares[0];
            
            result &= HAL_TIM_PWM_Start_DMA(_htim, _channel, timerCompares, length) == HAL_OK;
            result &= HAL_TIM_Base_Start_DMA(_htim, timerPeriods, length) == HAL_OK;
            return result;
        }

        uint32_t countImpulses() {
            uint32_t dataLeftToTransmit = _htim->hdma[TIM_DMA_ID_UPDATE]->Instance->CNDTR;
            uint32_t result = _dataLength - dataLeftToTransmit - _impulsesTransmitted;
            _impulsesTransmitted = _dataLength - dataLeftToTransmit;
            return result;
        }

        bool isSameTimer(TIM_HandleTypeDef* htim) {
            return htim->Instance == _htim->Instance;
        }

        void stop() {
            _htim->Instance->CR1 &= ~(TIM_CR1_CEN);
            // __HAL_TIM_DISABLE_DMA(_htim, TIM_DMA_CC2);
            // __HAL_TIM_DISABLE(_htim);
            // TIM_CHANNEL_STATE_SET(_htim,_channel,HAL_TIM_CHANNEL_STATE_READY);
            // _htim->State = HAL_TIM_STATE_READY;
            HAL_TIM_Base_Stop_DMA(_htim);
            HAL_TIM_PWM_Stop_DMA(_htim, _channel);
        }

    private:
        TIM_HandleTypeDef* _htim;
        uint32_t _channel;
        uint32_t _impulsesTransmitted = 0;
        std::size_t _dataLength = 0;
    };
} // namespace SMC