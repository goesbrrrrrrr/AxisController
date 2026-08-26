#pragma once

#include <cstddef>
#include <cstdint>

namespace SMC {
    class IUart {
    public:
        virtual bool transmit(uint8_t* data, std::size_t dataLength) = 0;
        virtual bool receive(uint8_t* data, std::size_t dataLength) = 0;
    };
} // namespace SMC