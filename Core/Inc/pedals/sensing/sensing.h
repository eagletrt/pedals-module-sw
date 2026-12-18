#ifndef SENSING_H
#define SENSING_H

#include <stdint.h>
#include <stddef.h>

enum SensingReturnCode : uint8_t {
    SENSING_RC_OK = 0,
    SENSING_RC_NULL_POINTER,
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

constexpr struct SensingHandler sensing_handler_default = {
    .higher_limit = {
                     [SENSING_CHANNEL_APPS_1] = 5.0F,
                     [SENSING_CHANNEL_APPS_2] = 3.0F,
                     [SENSING_CHANNEL_BPPS] = 3.7F,
                     [SENSING_CHANNEL_BSPS_REAR] = 4.5F,
                     [SENSING_CHANNEL_BSPS_FRONT] = 4.5F,
                     },
    .lower_limit = {
                     [SENSING_CHANNEL_APPS_1] = 3.47F,
                     [SENSING_CHANNEL_APPS_2] = 1.36F,
                     [SENSING_CHANNEL_BPPS] = 2.6F,
                     [SENSING_CHANNEL_BSPS_REAR] = 0.5F,
                     [SENSING_CHANNEL_BSPS_FRONT] = 0.5F,
                     },
};

#endif // SENSING_H
