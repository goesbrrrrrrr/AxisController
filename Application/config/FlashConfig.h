#pragma once

#include <al.h>
#include <al/Driver/Flash/Stm32l433FlashSectorController.h>
#include <al/Driver/Flash/FlashDescription.h>
#include <al/Driver/FileSystem/FileSystemConfig.h>

using namespace al;

static constexpr size_t SectorSize = 2 * 1024;
static constexpr size_t TotalSectorCount = 256;


static constexpr size_t FlashSize = TotalSectorCount * SectorSize;
static constexpr size_t FlashBegin = 0;
static constexpr size_t FlashEnd = FlashBegin + FlashSize;


constexpr const Driver::Flash::FlashSectorConfig sectorConfig[] =     {
        // Sectors configuration array
        {2 * 1024, 128},
        {2 * 1024, 128},
        {     0 , 0 }
};

constexpr const Driver::Flash::FlashDescription flashDescription  {
    0x8000000,	// Flash base address
    sectorConfig
};

#if defined(LEGACY_FILESYSTEM_FLASH_ADDRESS)
static constexpr size_t FileSystemBegin = (TotalSectorCount - 3) * SectorSize;
#else
static constexpr size_t FileSystemBegin = (TotalSectorCount - 3) * SectorSize;
#endif
static constexpr Driver::FileSystemConfig FileSystemConfig{{FileSystemBegin, FileSystemBegin + SectorSize}, SectorSize};

static constexpr size_t FileSystemSize = ::FileSystemConfig.blockSize * 2;

using FlashController = Driver::Flash::Stm32L433FlashSectorController; //same defines used in stm32g4