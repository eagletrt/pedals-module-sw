#ifndef ADC_CONVERSIONERSION_H
#define ADC_CONVERSIONERSION_H

#include <stdint.h>

constexpr float adc_conversion_12bit_to_volt = 3.3F / 4095.0F;
constexpr float adc_conversion_common_divider = 18.0F / (11.8F + 18.0F);
constexpr float adc_conversion_bots_divider = 47.0F / (330.0F + 47.0F);
constexpr float adc_conversion_bsps_front_calibration = 1.005F;
constexpr float adc_conversion_bsps_rear_calibration = 1.006F;
constexpr float adc_conversion_bsps_max_bar = 100.0F;
constexpr float adc_conversion_bsps_min_bar = 0.0F;

#define ADC_CONVERSION_SENSE_5V_RAW_TO_VOLT(raw) ((raw) * (adc_conversion_12bit_to_volt / adc_conversion_common_divider))
#define ADC_CONVERSION_BSPS_FRONT_RAW_TO_VOLT(raw) ((raw) * (adc_conversion_12bit_to_volt / adc_conversion_common_divider * adc_conversion_bsps_front_calibration))
#define ADC_CONVERSION_BSPS_REAR_RAW_TO_VOLT(raw) ((raw) * (adc_conversion_12bit_to_volt / adc_conversion_common_divider * adc_conversion_bsps_rear_calibration))
#define ADC_CONVERSION_BOTS_RAW_TO_VOLT(raw) ((raw) * (adc_conversion_12bit_to_volt / adc_conversion_bots_divider))
#define ADC_CONVERSION_BPPS_RAW_TO_VOLT(raw) ((raw) * (adc_conversion_12bit_to_volt / adc_conversion_common_divider))
#define ADC_CONVERSION_APPS_1_RAW_TO_VOLT(raw) ((raw) * (adc_conversion_12bit_to_volt / adc_conversion_common_divider))
#define ADC_CONVERSION_APPS_2_RAW_TO_VOLT(raw) ((raw) * (adc_conversion_12bit_to_volt / adc_conversion_common_divider))
#define ADC_CONVERSION_APPS_3_RAW_TO_VOLT(raw) ((raw) * (adc_conversion_12bit_to_volt / adc_conversion_common_divider))

#endif // ADC_CONVERSIONERSION_H
