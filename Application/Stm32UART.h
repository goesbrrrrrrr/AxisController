#pragma once

#include <cstddef>
#include <cstdint>

#include <UART.h> 
#include <al.h>
#include <al/Driver/Cpu/Cmsis/CmsisDevice.h>
#include <usart.h>

namespace SMC {
    using namespace al;

    class Stm32SingleWireUart : public IUart {
        using uart_t = UART_HandleTypeDef;

    public:
        Stm32SingleWireUart(uart_t* uart) :
            _uart(uart) {
                HAL_HalfDuplex_Init(_uart);
            };

        bool transmit(uint8_t* data, std::size_t dataLength) override {
            bool result = HAL_HalfDuplex_EnableTransmitter(_uart) == HAL_OK;
            result &= HAL_UART_Transmit(_uart, data, dataLength, _maxTimeout) == HAL_OK;
            return result;
        };

        bool receive(uint8_t* data, std::size_t dataLength) override {
            bool result = HAL_HalfDuplex_EnableReceiver(_uart) == HAL_OK;
            result &= HAL_UART_Receive(_uart, data, dataLength, _maxTimeout) == HAL_OK;
            return result;
        };

    private:
        static constexpr uint32_t _maxTimeout = 100;
        uart_t* _uart;
    };
} // namespace SMC