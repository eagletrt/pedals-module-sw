#ifndef SENSING_H
#define SENSING_H

#include <stdint.h>
#include <stddef.h>

constexpr float sensing_default_apps1_limit_higher = 5.0F;
constexpr float sensing_default_apps1_limit_lower = 3.47F;

constexpr float sensing_default_apps2_limit_higher = 3.0F;
constexpr float sensing_default_apps2_limit_lower = 1.36F;

constexpr float sensing_default_apps3_limit_higher = 0.0F;
constexpr float sensing_default_apps3_limit_lower = 0.0F;

constexpr float sensing_default_bpps_limit_higher = 3.7F;
constexpr float sensing_default_bpps_limit_lower = 2.6F;

constexpr float sensing_default_bsps_limit_higher = 4.5F;
constexpr float sensing_default_bsps_limit_lower = 0.5F;

constexpr float adc_conv_12bit_volt_to = 3.3F / 4095.0F;
constexpr float adc_conv_common_divider = 18.0F / (11.8F + 18.0F);
constexpr float adc_conv_bots_divider = 47.0F / (330.0F + 47.0F);
constexpr float adc_conv_bsps_front_calibration = 1.005F;
constexpr float adc_conv_bsps_rear_calibration = 1.006F;
constexpr float adc_conv_bsps_max_bar = 100.0F;
constexpr float adc_conv_bsps_min_bar = 0.0F;

enum SensingReturnCode : uint8_t {
    SENSING_RC_OK = 0,
    SENSING_RC_ERROR,
};

enum SensingChannel : uint8_t {
    SENSING_CHANNEL_SENSE_5V = 0,
    SENSING_CHANNEL_BSPS_FRONT,
    SENSING_CHANNEL_BSPS_REAR,
    SENSING_CHANNEL_BOTS,
    SENSING_CHANNEL_BPPS,
    SENSING_CHANNEL_APPS_3,
    SENSING_CHANNEL_APPS_2,
    SENSING_CHANNEL_APPS_1,
    SENSING_CHANNELS_COUNT,
};

struct SensingHandler {
    float higher_limit[SENSING_CHANNELS_COUNT];
    float lower_limit[SENSING_CHANNELS_COUNT];
    float voltages[SENSING_CHANNELS_COUNT];
};

#endif // SENSING_H
