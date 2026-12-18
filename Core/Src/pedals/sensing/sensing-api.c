#include "sensing-api.h"

#include "throttle-api.h"
#include "brake-api.h"
#include "bots-api.h"

#include <string.h>
#include "eagletrt-api.h"

EAGLETRT_STATIC struct SensingHandler sensing_handler;

EAGLETRT_STATIC_INLINE float prv_sensing_api_normalize(enum SensingChannel channel) {
    return (sensing_handler.voltages[channel] - sensing_handler.lower_limit[channel]) *
           (1 /
            (sensing_handler.higher_limit[channel] - sensing_handler.lower_limit[channel]));
}

enum SensingReturnCode sensing_api_init() {

    //TODO: read calibration data from flash if valid (when the calibration
    //      module will be implemented)

    sensing_handler = (struct SensingHandler){
        .higher_limit = {
                         [SENSING_CHANNEL_APPS_1] = sensing_default_apps1_limit_higher,
                         [SENSING_CHANNEL_APPS_2] = sensing_default_apps2_limit_higher,
                         [SENSING_CHANNEL_BPPS] = sensing_default_bpps_limit_higher,
                         [SENSING_CHANNEL_BSPS_REAR] = sensing_default_bsps_limit_higher,
                         [SENSING_CHANNEL_BSPS_FRONT] = sensing_default_bsps_limit_higher,
                         },
        .lower_limit = {
                         [SENSING_CHANNEL_APPS_1] = sensing_default_apps1_limit_lower,
                         [SENSING_CHANNEL_APPS_2] = sensing_default_apps2_limit_lower,
                         [SENSING_CHANNEL_BPPS] = sensing_default_bpps_limit_lower,
                         [SENSING_CHANNEL_BSPS_REAR] = sensing_default_bsps_limit_lower,
                         [SENSING_CHANNEL_BSPS_FRONT] = sensing_default_bsps_limit_lower,
                         },
    };

    return SENSING_RC_OK;
}

enum SensingReturnCode sensing_api_set_raw_voltages(const float new_voltages[SENSING_CHANNELS_COUNT]) {
    memcpy(sensing_handler.voltages, new_voltages, SENSING_CHANNELS_COUNT);

    return SENSING_RC_OK;
}

float sensing_api_get_raw_voltage(enum SensingChannel channel) {
    return sensing_handler.voltages[channel];
}

void sensing_api_update_apps(void) {
    float apps1 = EAGLETRT_API_CLAMP(
        prv_sensing_api_normalize(SENSING_CHANNEL_APPS_1), 0.0F, 1.0F);
    float apps2 = EAGLETRT_API_CLAMP(
        prv_sensing_api_normalize(SENSING_CHANNEL_APPS_2), 0.0F, 1.0F);

    throttle_api_update_pedal_values(apps1, apps2);
}

//TODO: unsborrare the brake module
void sensing_api_update_brake(void) {
    brake_api_set_pressure_voltages(
        sensing_api_get_raw_voltage(SENSING_CHANNEL_BSPS_FRONT),
        sensing_api_get_raw_voltage(SENSING_CHANNEL_BSPS_REAR));

    brake_api_set_front_pressure(
        eagletrt_api_mapf(
            sensing_api_get_raw_voltage(SENSING_CHANNEL_BSPS_FRONT),
            0.5F,
            4.5F,
            0.0F,
            100.0F));
    brake_api_set_rear_pressure(
        eagletrt_api_mapf(
            sensing_api_get_raw_voltage(SENSING_CHANNEL_BSPS_REAR),
            0.5F,
            4.5F,
            0.0F,
            100.0F));
}

//TODO: bots module to be exploded
void sensing_api_update_bots(void) {
    bots_api_set_voltage(sensing_api_get_raw_voltage(SENSING_CHANNEL_BOTS));
}
