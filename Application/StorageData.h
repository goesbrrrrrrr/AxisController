#pragma once

#include <array>
#include <cstdint>

namespace SMC {

    struct StorageData {
        uint32_t valid {};
        uint32_t keyboardSpeedHz {};
        uint32_t accelerationHzPerSecond{};
        uint32_t accelerationStartSpeedHz{};
        std::array<uint32_t, 2> motorCurrentMilliamps {};
        std::array<uint32_t, 2> microstep {};
    };
} // namespace SMC
