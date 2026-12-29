/*!
 * \file    sensing-api.c
 * \authors Matteo Grande [mattwexx2929@gmail.com]
 * \brief   Implementations of the api functions of the sensing module
 */

#include "sensing-api.h"

#include "throttle-api.h"
#include "brake-api.h"
#include "bots-api.h"

#include <string.h>
#include "eagletrt-api.h"

EAGLETRT_STATIC struct SensingHandler sensing_handler;

/*!
 * \brief  Normalize the selected \p channel
 * \param  channel Channel to normalize
 * \return The normalize voltage of the \p channel
 */
EAGLETRT_STATIC_INLINE float prv_sensing_api_normalize(enum SensingChannel channel) {
    return (sensing_handler.voltages[channel] - sensing_handler.lower_limit[channel]) *
           (1 / (sensing_handler.higher_limit[channel] - sensing_handler.lower_limit[channel]));
}

enum SensingReturnCode sensing_api_init() {

    //TODO: read calibration data from flash if valid (when the calibration
    //      module will be implemented)

    sensing_handler = sensing_handler_default;

    return SENSING_RC_OK;
}

enum SensingReturnCode sensing_api_set_raw_voltages(const float new_voltages[SENSING_CHANNELS_COUNT]) {
    if (new_voltages == nullptr) {
        return SENSING_RC_NULL_POINTER;
    }

    memcpy(sensing_handler.voltages, new_voltages, sizeof(sensing_handler.voltages));

    return SENSING_RC_OK;
}

float sensing_api_get_raw_voltage(enum SensingChannel channel) {
    if (channel >= SENSING_CHANNELS_COUNT) {
        return 0.0F;
    }

    return sensing_handler.voltages[channel];
}

void sensing_api_update_apps(void) {
    float apps_voltage[THROTTLE_ID_COUNT] = {
        sensing_api_get_raw_voltage(SENSING_CHANNEL_APPS_1),
        sensing_api_get_raw_voltage(SENSING_CHANNEL_APPS_2),
    };
    float apps_values[THROTTLE_ID_COUNT] = {
        EAGLETRT_API_CLAMP(prv_sensing_api_normalize(SENSING_CHANNEL_APPS_1), 0.0F, 1.0F),
        EAGLETRT_API_CLAMP(prv_sensing_api_normalize(SENSING_CHANNEL_APPS_2), 0.0F, 1.0F),
    };

    throttle_api_set_apps_voltages(apps_voltage);
    throttle_api_update_pedal_values(apps_values);
}

//TODO: rehaul the brake module
void sensing_api_update_brake(void) {
    brake_api_set_pressure_voltages(
        sensing_api_get_raw_voltage(SENSING_CHANNEL_BSPS_FRONT),
        sensing_api_get_raw_voltage(SENSING_CHANNEL_BSPS_REAR));

    brake_api_set_front_pressure(
        eagletrt_api_mapf(
            sensing_api_get_raw_voltage(SENSING_CHANNEL_BSPS_FRONT),
            sensing_bsps_lower_limit,
            sensing_bsps_higher_limit,
            0.0F,
            100.0F));
    brake_api_set_rear_pressure(
        eagletrt_api_mapf(
            sensing_api_get_raw_voltage(SENSING_CHANNEL_BSPS_REAR),
            sensing_bsps_lower_limit,
            sensing_bsps_higher_limit,
            0.0F,
            100.0F));
}

//TODO: bots module to be exploded
void sensing_api_update_bots(void) {
    bots_api_set_voltage(sensing_api_get_raw_voltage(SENSING_CHANNEL_BOTS));
}
