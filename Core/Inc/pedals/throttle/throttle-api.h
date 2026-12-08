#ifndef THROTTLE_API_H
#define THROTTLE_API_H

#include "throttle.h"

/*!
 * \brief function to initialise the external callbacks related to the timer
 *
 * \param start_timer pointer to function that will start the timer to check for implausibility
 * \param stop_timer pointer to function that will reset the implausibility timer
 * \param updated_hook Callback that updates the status of the module
 *
 * \return enum ThrottleReturnCode status of the operation
 */
enum ThrottleReturnCode throttle_api_init(
    throttle_timer_callback start_timer,
    throttle_timer_callback stop_timer,
    throttle_update_hook_callback update_hook);

/*!
 * \brief Function to call when ADC completed its conversions. It saves values into the throttle
 *
 * \param apps1 Percentage of pedal travel read from APPS1, must be in range [0,1] or -1 if the original sensor read an out of bound value
 * \param apps2 Percentage of pedal travel read from APPS2, must be in range [0,1] or -1 if the original sensor read an out of bound value
 * \param apps3 Percentage of pedal travel read from APPS3, must be in range [0,1] or -1 if the original sensor read an out of bound value
 */
void throttle_api_update_pedal_values(float apps1, float apps2, float apps3);

/*!
 * \brief Updates the combined throttle pedal travel percentage and its status as a consequence
 */
void throttle_api_routine_task(uint8_t task_id);

/*!
 * \brief Function to get the newest value of the throttle pedal travel
 *
 * \return float containing the percentage in range [0,1]
 */
float throttle_api_get_travel_percentage(void);

/*!
 * \brief Function to get the latest state of the throttle
 *
 * \return enum ThrottleStatus throttle's current state
 */
enum ThrottleStatus throttle_api_get_status(void);

/*!
 * \brief Returns last percentage from an APPS
 *
 * \param id enum ThrottleId that identifies which APPS you want the value of
 * \return float percentage in range [0,1]
 */
float throttle_api_get_apps(enum ThrottleId apps_id);

/*! \brief Function to activate when implausibility timer goes off */
void throttle_api_implausibility_timeout_trigger(void);

/*!
 * \brief Sends throttle status to CAN at a certain rate
 */
void throttle_api_send_status_task(uint8_t task_id);

/*! \brief Store the raw APPS sensor voltages [V] */
void throttle_api_set_apps_voltages(float apps1, float apps2, float apps3);

/*! \brief Send raw APPS and brake pressure sensor voltages (PedalsThrottleVoltages) on CAN */
void throttle_api_send_voltages_task(uint8_t task_id);

#endif //THROTTLE_API_H
