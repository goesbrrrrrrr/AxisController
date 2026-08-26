#pragma once

#include <stm32g4xx_hal_adc.h>

#include <al.h>
#include <al/Driver/Adc/VoltageSensor.h>

namespace SMC {
    using namespace al;

    class Stm32VoltageSensor : public Driver::IVoltageSensor {
	public:
		Stm32VoltageSensor(ADC_HandleTypeDef* adc, uint32_t injectRank, float vRef = 3.3f) : _adc(adc), _injectRank(injectRank), _vRef(vRef) {
		}

		float getVoltage() override {
			HAL_ADCEx_InjectedStart(_adc);
			_rawValue = HAL_ADCEx_InjectedGetValue(_adc, _injectRank);
			_vOut = (_rawValue * _vRef) / (_maxAdcValue);

			return _vOut;
		}

		float getVoltage(float expectedVoltage, size_t averagingSamplesCount = 1) override {
			return Driver::IVoltageSensor::getVoltage(expectedVoltage, averagingSamplesCount);
		}
	private:
		ADC_HandleTypeDef* _adc;
		uint32_t _injectRank;
		uint32_t _rawValue = 0;

		const uint32_t _maxTimeOutAdc = 50;
		const float _vRef = 3.3f;
		const uint32_t _maxAdcValue = (1 << 12) - 1;

		float _vOut = -1.0f;
	};
} // namespace SMC