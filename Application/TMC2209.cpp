#include "TMC2209.h"
#include <cmath>

namespace SMC {
    using namespace al;
    bool TMC2209::initialize() {
        bool result = true;
        result &= enable();
        result &= setUartMode();
        result &= setRegistersToDefaults();
        result &= clearDriveError();
        result &= minimizeMotorCurrent();
        result &= disable();
        result &= disableAutomaticCurrentScaling();
        result &= disableAutomaticGradientAdaptation();
        return result;
    }

    bool TMC2209::setMicrostep(MicrostepResolution mstep) {
        bool result = true;
        auto reply = readRegister(Registers::GCONF);
        result &= reply.success;
        reply.reg |= (1 << 7);
        result &= writeRegister(Registers::GCONF, reply.reg);
        reply = readRegister(Registers::CHOPCONF);
        result &= reply.success;
        reply.reg &= ~((0b1111 << 24) | (1 << 28)); //clear mstep and disable interpolation
        reply.reg |= (static_cast<uint8_t>(mstep) << 24);
        result &= writeRegister(Registers::CHOPCONF, reply.reg);
        return result;
    }

    bool TMC2209::setCurrentParameters(uint8_t runCurrent, uint8_t holdCurrent, uint8_t holdDelay) {
        if (runCurrent > 31 && holdDelay > 15 && holdCurrent > 15) {
            return false;
        }
        _current.irun = runCurrent;
        _current.ihold = holdCurrent;
        _current.iholddelay = holdDelay;
        return writeRegister(Registers::IHOLD_IRUN, _current.bytes);
    }

    bool TMC2209::isCommunicating() {
        return (getVersion() == Constants::version);
    }

    uint8_t TMC2209::getVersion() {
        Input input;
        input.bytes = readRegister(Registers::IOIN).reg;

        return input.version;
    }

    bool TMC2209::setUartMode() {
        _gconf.bytes = 0;
        _gconf.i_scale_analog = 0;
        _gconf.pdn_disable = 1;
        _gconf.mstep_reg_select = 1;
        _gconf.multistep_filt = 1;
        _gconf.enable_spread_cycle = 1;
        return writeRegister(Registers::GCONF, _gconf.bytes);
    }

    bool TMC2209::setRegistersToDefaults() {
        bool result = true;
        _current.bytes = 0;
        _current.ihold = Constants::iHoldDefault;
        _current.irun = Constants::iRunDefault;
        _current.iholddelay = Constants::iHoldDelayDefault;
        result &= writeRegister(Registers::IHOLD_IRUN, _current.bytes);

        _chopconf.bytes = Constants::chopperConfigDefault;
        _chopconf.tbl = Constants::tblDefault;
        _chopconf.hend = Constants::hendDefault;
        _chopconf.hstart = Constants::hstartDefault;
        _chopconf.toff = Constants::toffDefault;
        result &= writeRegister(Registers::CHOPCONF, _chopconf.bytes);

        _pwmconf.bytes = Constants::pwmConfigDefault;
        result &= writeRegister(Registers::PWMCONF, _pwmconf.bytes);

        _coolconf.bytes = Constants::coolconfDefault;
        result &= writeRegister(Registers::COOLCONF, _coolconf.bytes);

        result &= writeRegister(Registers::TPOWERDOWN, Constants::tpowerdownDefault);
        result &= writeRegister(Registers::TPWMTHRS, Constants::tpwmthrsDefault);
        result &= writeRegister(Registers::VACTUAL, Constants::vactualDefault);
        result &= writeRegister(Registers::TCOOLTHRS, Constants::tcoolthrsDefault);
        result &= writeRegister(Registers::SGTHRS, Constants::sgthrsDefault);
        result &= writeRegister(Registers::COOLCONF, Constants::coolconfDefault);

        return result;
    }

    bool TMC2209::setCurrent(float amps, float rSense, float holdMultiplier) {
        uint8_t CS = static_cast<int>(32.0 * 1.41421 * amps * (rSense + 0.02) / 0.325) - 1;
        // If Current Scale is too low, turn on high sensitivity R_sense and calculate again
        if (CS < 16) {
            enableVSense();
            CS = 32.0 * 1.41421 * amps * (rSense + 0.02) / 0.180 - 1;
        } else { // If CS >= 16, turn off high_sense_r
            disableVSense();
        }

        if (CS > 31) {
            CS = 31;
        }

        _current.irun = CS;
        _current.ihold = CS * holdMultiplier;
        if(writeRegister(Registers::IHOLD_IRUN, _current.bytes)){
            _configCurrent = {amps,holdMultiplier,rSense};
            return true;
        }
        return false;
    }

    bool TMC2209::setMicrostep(uint32_t mstep){
        switch(mstep){
            case 1:
                setMicrostep(MicrostepResolution::MRES_001);
                break;
            case 2:
                setMicrostep(MicrostepResolution::MRES_002);
                break;
            case 4:
                setMicrostep(MicrostepResolution::MRES_004);
                break;
            case 8:
                setMicrostep(MicrostepResolution::MRES_008);
                break;
            case 16:
                setMicrostep(MicrostepResolution::MRES_016);
                break;
            case 32:
                setMicrostep(MicrostepResolution::MRES_032);
                break;
            case 64:
                setMicrostep(MicrostepResolution::MRES_064);
                break;
            case 128:
                setMicrostep(MicrostepResolution::MRES_128);
                break;
            case 256:
                setMicrostep(MicrostepResolution::MRES_256);
                break;
            default:
                return false;
        }
        return true;
    }

    uint32_t TMC2209::getMicrostep(){
        auto reply = readRegister(Registers::CHOPCONF);
        if(!reply.success){
            return 0;
        }
        uint32_t currentMStep = ((0b1111 << 24) & (reply.reg)) >> 24;
        return (1 << (8 - currentMStep));
    }

    bool TMC2209::clearDriveError() {
        GlobalStatusUnion gstatus;
        gstatus.bytes = 0;
        gstatus.global_status.drv_err = 1;
        return writeRegister(Registers::GSTAT, gstatus.bytes);
    }

    bool TMC2209::minimizeMotorCurrent() {
        _current.irun = Constants::currentSettingMin;
        _current.ihold = Constants::currentSettingMin;
        return writeRegister(Registers::IHOLD_IRUN, _current.bytes);
    }

    bool TMC2209::enableAutomaticCurrentScaling() {
        _pwmconf.pwm_autoscale = 1;
        return writeRegister(Registers::PWMCONF, _pwmconf.bytes);
    }

    bool TMC2209::disableAutomaticCurrentScaling() {
        _pwmconf.pwm_autoscale = 0;
        return writeRegister(Registers::PWMCONF, _pwmconf.bytes);
    }

    bool TMC2209::enableAutomaticGradientAdaptation() {
        _pwmconf.pwm_autograd = 1;
        return writeRegister(Registers::PWMCONF, _pwmconf.bytes);
    }

    bool TMC2209::disableAutomaticGradientAdaptation() {
        _pwmconf.pwm_autograd = 0;
        return writeRegister(Registers::PWMCONF, _pwmconf.bytes);
    }

    bool TMC2209::writeRegister(Registers registerAddr, uint32_t data) {
        data = reverseData(data);
        _txBuffer[0] = Constants::SyncByte;
        _txBuffer[1] = static_cast<uint8_t>(_address);
        _txBuffer[2] = static_cast<uint8_t>(registerAddr) | Constants::WriteBit;
        for (uint8_t i = 0; i < Constants::DataLength; i++) {
            _txBuffer[3 + i] = (data >> (i * Constants::BitsInByte)) & Constants::MaxByteNumber;
        }
        _txBuffer[7] = crc8tmc(&_txBuffer[0], Constants::WriteSize - 1);

        return _uart.transmit(&_txBuffer[0], Constants::WriteSize);
    }

    TMC2209::ReadAccessReply TMC2209::readRegister(Registers registerAddr) {
        _txBuffer.fill(0);
        _rxBuffer.fill(0);
        ReadAccessReply result = {Constants::MaxByteNumber, true};

        _txBuffer[0] = Constants::SyncByte;
        _txBuffer[1] = static_cast<uint8_t>(_address);
        _txBuffer[2] = static_cast<uint8_t>(registerAddr);
        _txBuffer[3] = crc8tmc(&_txBuffer[0], 3);

        result.success &= _uart.transmit(&_txBuffer[0], 4);
        result.success &= _uart.receive(&_rxBuffer[0], 8);
        result.success &= (_rxBuffer[1] == 0xFF) &&
                          (_rxBuffer[2] == ((uint8_t)registerAddr)) &&
                          (crc8tmc(&_rxBuffer[0], 8 - 1) == _rxBuffer[7]); //check if received data is correct
        result.reg = reverseData(static_cast<uint32_t>((_rxBuffer[6] << 24) | (_rxBuffer[5] << 16) | (_rxBuffer[4] << 8) | (_rxBuffer[3])));
        return result;
    }

    uint8_t TMC2209::crc8tmc(uint8_t* data, size_t length) {
        uint8_t currentByte;
        uint8_t crc = 0;
        for (size_t i = 0; i < length; i++) { // Execute for all bytes of a message
            currentByte = data[i]; // Retrieve a byte to be sent from Array
            for (auto j = 0; j < 8; j++) {
                if ((crc >> 7) ^ (currentByte & 0x01)) { // update CRC based result of XOR operation
                    crc = (crc << 1) ^ 0x07;
                } else {
                    crc = (crc << 1);
                }
                currentByte = currentByte >> 1;
            } // for CRC bit
        } // for message byte
        return crc;
    }
    uint32_t TMC2209::reverseData(uint32_t data) {
        uint32_t reversed_data = 0;
        uint8_t right_shift;
        uint8_t left_shift;
        for (uint8_t i = 0; i < 4; ++i) {
            right_shift = (4 - i - 1) * 8;
            left_shift = i * 8;
            reversed_data |= ((data >> right_shift) & 0xFF) << left_shift;
        }
        return reversed_data;
    }
} // namespace SMC