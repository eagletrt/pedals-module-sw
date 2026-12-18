#ifndef SENSING_API_H
#define SENSING_API_H

#include "sensing.h"

enum SensingReturnCode sensing_api_init();

enum SensingReturnCode sensing_api_set_raw_voltages(const float new_voltages[SENSING_CHANNELS_COUNT]);

float sensing_api_get_raw_voltage(enum SensingChannel channel);

void sensing_api_update_apps(void);

void sensing_api_update_brake(void);

void sensing_api_update_bots(void);

#endif // SENSING_API_H
