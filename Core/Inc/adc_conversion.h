#ifndef ADC_CONVERSIONERSION_H
#define ADC_CONVERSIONERSION_H

#include <stdint.h>

constexpr float adc_conversion_12bit_to_volt = 3.3F / 4095.0F;
constexpr float adc_conversion_common_divider = 18.0F / (11.8F + 18.0F);
constexpr float adc_conversion_bots_divider = 47.0F / (330.0F + 47.0F);
constexpr float adc_conversion_bsps_max_bar = 100.0F;
constexpr float adc_conversion_bsps_min_bar = 0.0F;

#define ADC_CONVERSION_RAW_TO_VOLT(raw) ((raw) * (adc_conversion_12bit_to_volt / adc_conversion_common_divider))
#define ADC_CONVERSION_BOTS_RAW_TO_VOLT(raw) ((raw) * (adc_conversion_12bit_to_volt / adc_conversion_bots_divider))

#endif // ADC_CONVERSIONERSION_H
