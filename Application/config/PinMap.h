#pragma once

#if defined(HARDWARE_VERSION_1_0_0)
#include "Pinmap/1.0.0/Pinmap.h"
#define LOAD_ENABLE 0, 1
#elif not defined(HARDWARE_VERSION_2_0_0)
#error "No hardware version defined"
#endif
