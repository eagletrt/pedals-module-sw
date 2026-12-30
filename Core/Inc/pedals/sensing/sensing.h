/*!
 * \file    sensing.h
 * \authors Matteo Grande [mattwexx2929@gmail.com]
 * \brief   Definitions for the sensing module
 */

#ifndef SENSING_H
#define SENSING_H

#include <stdint.h>
#include <stddef.h>

/*! \brief upper bsps limit as specified in the data sheet */
constexpr float sensing_bsps_higher_limit = 4.5F;
/*! \brief lower bsps limit as specified in the data sheet */
constexpr float sensing_bsps_lower_limit = 0.5F;

/*! \brief Return codes for the module */
enum SensingReturnCode : uint8_t {
    SENSING_RC_OK = 0,       /*!< Function encountered no errors */
    SENSING_RC_NULL_POINTER, /*!< Function argument was a null pointer */
    SENSING_RC_ERROR,        /*!< Function encountered an error */
};

/*! \brief Channels from witch to sense */
enum SensingChannel : uint8_t {
    SENSING_CHANNEL_SENSE_5V = 0, /*!< sense 5v channel */
    SENSING_CHANNEL_BSPS_FRONT,   /*!< BSPS front channel */
    SENSING_CHANNEL_BSPS_REAR,    /*!< BSPS rear channel */
    SENSING_CHANNEL_BOTS,         /*!< BOTS channel */
    SENSING_CHANNEL_BPPS,         /*!< BPPS channel */
    SENSING_CHANNEL_APPS_3,       /*!< APPS3 channel */
    SENSING_CHANNEL_APPS_2,       /*!< APPS2 channel */
    SENSING_CHANNEL_APPS_1,       /*!< APPS1 channel */
    SENSING_CHANNELS_COUNT,       /*!< Total number of channels */
};

/*! \brief Handler of the module */
struct SensingHandler {
    float higher_limit[SENSING_CHANNELS_COUNT]; /*!< Higher voltage limit for each channel */
    float lower_limit[SENSING_CHANNELS_COUNT];  /*!< Lower voltage limit for each channel */
    float voltages[SENSING_CHANNELS_COUNT];     /*!< Voltages for each channel */
};

/*! \brief Default handler for the module */
constexpr struct SensingHandler sensing_handler_default = {
    .higher_limit = {
                     [SENSING_CHANNEL_APPS_1] = 5.0F,
                     [SENSING_CHANNEL_APPS_2] = 3.0F,
                     [SENSING_CHANNEL_BPPS] = 3.7F,
                     [SENSING_CHANNEL_BSPS_REAR] = sensing_bsps_higher_limit,
                     [SENSING_CHANNEL_BSPS_FRONT] = sensing_bsps_higher_limit,
                     },
    .lower_limit = {
                     [SENSING_CHANNEL_APPS_1] = 3.47F,
                     [SENSING_CHANNEL_APPS_2] = 1.36F,
                     [SENSING_CHANNEL_BPPS] = 2.6F,
                     [SENSING_CHANNEL_BSPS_REAR] = sensing_bsps_lower_limit,
                     [SENSING_CHANNEL_BSPS_FRONT] = sensing_bsps_lower_limit,
                     },
};

#endif // SENSING_H
