#pragma once
#include <al.h>
#include <al/Driver/Gpio/Gpio.h>
#include <al/Driver/Gpio/IPin.h>
#include <Stm32UART.h>
#include <array>
#include <bitset>
#include <cstdint>
#include <cwchar>
#include <iomanip>
// #include "dma.h"
//#include <tim.h>

namespace SMC {
    using namespace al;

    using uart_t = UART_HandleTypeDef;

    class TMC2209 {
    public:
        struct Constants {
            static constexpr uint8_t DataLength = 4;
            static constexpr uint8_t MaxByteNumber = 0xFF;
            static constexpr uint8_t BitsInByte = 8;
            static constexpr uint8_t SyncByte = 0b00000101;
            static constexpr uint8_t WriteBit = (1 << 7);
            static constexpr uint8_t WriteSize = 8; //64 bit
            static constexpr uint8_t percentMin = 0;
            static constexpr uint8_t percentMax = 100;
            static constexpr uint8_t currentSettingMin = 0;
            static constexpr uint8_t currentSettingMax = 31;
            static constexpr uint8_t holdDelayMin = 0;
            static constexpr uint8_t holdDelayMax = 15;
            static constexpr uint8_t iHoldDefault = 16;
            static constexpr uint8_t iRunDefault = 31;
            static constexpr uint8_t iHoldDelayDefault = 1;
            static constexpr uint8_t tpowerdownDefault = 20;

            static constexpr uint32_t tpwmthrsDefault = 0;
            static constexpr int32_t vactualDefault = 0;
            static constexpr int32_t vactualStepDirInterface = 0;

            // CoolStep and StallGuard Control Register Set
            static constexpr uint8_t tcoolthrsDefault = 0;
            static constexpr uint8_t sgthrsDefault = 0;
            static constexpr uint8_t coolconfDefault = 0;

            static constexpr uint32_t chopperConfigDefault = 0x10000053;
            static constexpr uint8_t tblDefault = 0b10;
            static constexpr uint8_t hendDefault = 0;
            static constexpr uint8_t hstartDefault = 5;
            static constexpr uint8_t toffDefault = 3;
            static constexpr uint8_t toffDisable = 0;

            // Edge and VSense control
            static constexpr uint8_t doubleEdgeDisable = 0;
            static constexpr uint8_t doubleEdgeEnable = 1;
            static constexpr uint8_t vsenseDisable = 0;
            static constexpr uint8_t vsenseEnable = 1;

            static constexpr uint32_t pwmConfigDefault = 0xC10D0024;

            static constexpr uint8_t pwmOffsetMin = 0;
            static constexpr uint8_t pwmOffsetMax = 255;
            static constexpr uint8_t pwmOffsetDefault = 0x24;

            static constexpr uint8_t pwmGradMin = 0;
            static constexpr uint8_t pwmGradMax = 255;
            static constexpr uint8_t pwmGradDefault = 0x14;

            static constexpr uint8_t version = 0x21;
        };
        enum class Registers : uint8_t {
            GCONF = 0x00, //GCONF – Global configuration flags
            GSTAT = 0x01, //GSTAT – Global status flags
            IFCNT = 0x02, //Interface transmission counter.
            SLAVECONF = 0x03, //SENDDELAY for read access (time until reply is sent):
            OTP_PROG = 0x04,
            OTP_READ = 0x05,
            IOIN = 0x06,
            FACTORY_CONF = 0x07,
            IHOLD_IRUN = 0x10,
            TPOWERDOWN = 0x11,
            TSTEP = 0x12,
            TPWMTHRS = 0x13,
            VACTUAL = 0x22,
            TCOOLTHRS = 0x14,
            SGTHRS = 0x40,
            SG_RESULT = 0x41,
            COOLCONF = 0x42, //COOLCONF – Smart Energy Control CoolStep
            MSCNT = 0x6A, //Microstep counter
            MSCURACT = 0x6B, //Actual microstep current for motor phase
            CHOPCONF = 0x6C,
            DRV_STATUS = 0x6F,
            PWMCONF = 0x70,
            PWM_SCALE = 0x71,
            PWM_AUTO = 0x72,
        };

        enum class TMCAddress {
            ADDRESS_0 = 0,
            ADDRESS_1 = 1,
            ADDRESS_2 = 2,
            ADDRESS_3 = 3,
        };

        enum class MicrostepResolution {
            MRES_256 = 0b0000,
            MRES_128 = 0b0001,
            MRES_064 = 0b0010,
            MRES_032 = 0b0011,
            MRES_016 = 0b0100,
            MRES_008 = 0b0101,
            MRES_004 = 0b0110,
            MRES_002 = 0b0111,
            MRES_001 = 0b1000,
        };

        struct ReadAccessReply {
            uint32_t reg;
            bool success;
        };
        union DriverCurrent {
            struct
            {
                uint32_t ihold : 5;
                uint32_t reserved_0 : 3;
                uint32_t irun : 5;
                uint32_t reserved_1 : 3;
                uint32_t iholddelay : 4;
                uint32_t reserved_2 : 12;
            };
            uint32_t bytes;
        };

        union GlobalConfig {
            struct
            {
                uint32_t i_scale_analog : 1;
                uint32_t internal_rsense : 1;
                uint32_t enable_spread_cycle : 1;
                uint32_t shaft : 1;
                uint32_t index_otpw : 1;
                uint32_t index_step : 1;
                uint32_t pdn_disable : 1;
                uint32_t mstep_reg_select : 1;
                uint32_t multistep_filt : 1;
                uint32_t test_mode : 1;
                uint32_t reserved : 22;
            };
            uint32_t bytes;
        };

        union ChopperConfig {
            struct
            {
                uint32_t toff : 4;
                uint32_t hstart : 3;
                uint32_t hend : 4;
                uint32_t reserved_0 : 4;
                uint32_t tbl : 2;
                uint32_t vsense : 1;
                uint32_t reserved_1 : 6;
                uint32_t mres : 4;
                uint32_t interpolation : 1;
                uint32_t double_edge : 1;
                uint32_t diss2g : 1;
                uint32_t diss2vs : 1;
            };
            uint32_t bytes;
        };
        union PwmConfig {
            struct
            {
                uint32_t pwm_offset : 8;
                uint32_t pwm_grad : 8;
                uint32_t pwm_freq : 2;
                uint32_t pwm_autoscale : 1;
                uint32_t pwm_autograd : 1;
                uint32_t freewheel : 2;
                uint32_t reserved : 2;
                uint32_t pwm_reg : 4;
                uint32_t pwm_lim : 4;
            };
            uint32_t bytes;
        };
        union CoolConfig {
            struct
            {
                uint32_t semin : 4;
                uint32_t reserved_0 : 1;
                uint32_t seup : 2;
                uint32_t reserved_1 : 1;
                uint32_t semax : 4;
                uint32_t reserved_2 : 1;
                uint32_t sedn : 2;
                uint32_t seimin : 1;
                uint32_t reserved_3 : 16;
            };
            uint32_t bytes;
        };
        struct GlobalStatus {
            uint32_t reset : 1;
            uint32_t drv_err : 1;
            uint32_t uv_cp : 1;
            uint32_t reserved : 29;
        };
        union GlobalStatusUnion {
            struct
            {
                GlobalStatus global_status;
            };
            uint32_t bytes;
        };
        union Input {
            struct
            {
                uint32_t enn : 1;
                uint32_t reserved_0 : 1;
                uint32_t ms1 : 1;
                uint32_t ms2 : 1;
                uint32_t diag : 1;
                uint32_t reserved_1 : 1;
                uint32_t pdn_serial : 1;
                uint32_t step : 1;
                uint32_t spread_en : 1;
                uint32_t dir : 1;
                uint32_t reserved_2 : 14;
                uint32_t version : 8;
            };
            uint32_t bytes;
        };

        struct Current {
            float run = 0.f;
            float hold = 0.f;
            float rsense = 0.1f;
        };

        TMC2209(IUart& uart, Driver::Gpio::IPin& enablePin, long serial_baud_rate = 115200,
            TMCAddress address = TMCAddress::ADDRESS_0) :
            _uart(uart),
            _enablePin(enablePin),
            _address(address) {}

        bool enable() {
            return _enablePin.reset();
        }

        bool disable() {
            return _enablePin.set();
        }

        bool setState(bool on) {
            if (on) {
                return enable();
            }
            return disable();
        }

        bool isEnabled() {
            return _enablePin.read();
        }

        bool initialize();

        bool setMicrostep(MicrostepResolution mstep);

        bool setMicrostep(uint32_t mstep);

        uint32_t getMicrostep();

        bool isCommunicating();

        bool setCurrent(float amps, float rSense, float holdMultiplier = 0.5f);

        Current getCurrent(){ return _configCurrent; }

        bool writeRegister(Registers registerAddr, uint32_t data);

        ReadAccessReply readRegister(Registers registerAddr);

    private:
        uint8_t getVersion();

        bool setUartMode();

        bool setCurrentParameters(uint8_t runCurrent, uint8_t holdCurrent, uint8_t holdDelay);

        bool setRegistersToDefaults();

        bool clearDriveError();

        bool minimizeMotorCurrent();

        bool enableAutomaticCurrentScaling();

        bool disableAutomaticCurrentScaling();

        bool enableAutomaticGradientAdaptation();

        bool disableAutomaticGradientAdaptation();

        uint8_t crc8tmc(uint8_t* data, size_t length);

        uint32_t reverseData(uint32_t data);

        void enableVSense() {
            _chopconf.vsense = 1;
            writeRegister(Registers::CHOPCONF, _chopconf.bytes);
        }

        void disableVSense() {
            _chopconf.vsense = 0;
            writeRegister(Registers::CHOPCONF, _chopconf.bytes);
        }

    private:
        std::array<uint8_t, 8> _txBuffer;
        std::array<uint8_t, 16> _rxBuffer;
        constexpr static int _fclk = 12000000; // default 12MHz internal clk
        constexpr static float _tclk = 1.0 / _fclk;
        constexpr static uint32_t _maxTimeout = 500;
        uint_fast16_t _resolution = 512;

        IUart& _uart;
        Driver::Gpio::IPin& _enablePin;
        TMCAddress _address;
        DriverCurrent _current;
        GlobalConfig _gconf;
        ChopperConfig _chopconf;
        PwmConfig _pwmconf;
        CoolConfig _coolconf;

        Driver::Gpio::Pin::ID _dir;
        Driver::Gpio::Pin::ID _nEn;
        Driver::Gpio::Pin::ID _index;
        Driver::Gpio::Pin::ID _spread;
        Driver::Gpio::Pin::ID _diag;

        Current _configCurrent;
    };
} // namespace SMC