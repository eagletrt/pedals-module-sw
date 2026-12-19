/*!
 * \file    sensing-api.h
 * \authors Matteo Grande [mattwexx2929@gmail.com]
 * \brief   Definitions of the api functions of the sensing module
 */

#ifndef SENSING_API_H
#define SENSING_API_H

#include "sensing.h"

/*!
 * \brief   Initialize the module
 * \details If available the configuration will be read from persistent storage
 *
 * \retval  SENSING_RC_OK The module initialized successfully
 * \retval  SENSING_RC_ERROR The module didn't initialize properly
 */
enum SensingReturnCode sensing_api_init();

/*!
 * \brief   Sets the voltages of all channels
 *
 * \param   new_voltages The values to be set
 *
 * \retval  SENSING_RC_OK No errors were encoutered
 * \retval  SENSING_RC_NULL_POINTER \p new_voltages was a null pointer
 * \retval  SENSING_RC_ERROR An error was encountered
 */
enum SensingReturnCode sensing_api_set_raw_voltages(const float new_voltages[SENSING_CHANNELS_COUNT]);

/*!
 * \brief  Gets the voltage of the \p channel
 *
 * \param  channel The channel from where to get the voltage
 *
 * \return The voltage of \p channel
 */
float sensing_api_get_raw_voltage(enum SensingChannel channel);

/*! \brief update the apps throttle values */
void sensing_api_update_apps(void);

/*! \brief update the brakes values */
void sensing_api_update_brake(void);

/*! \brief update the bots values */
void sensing_api_update_bots(void);

#endif // SENSING_API_H
