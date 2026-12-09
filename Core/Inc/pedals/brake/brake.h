#ifndef BRAKE_H
#define BRAKE_H

#include <stdint.h>

/*! \brief brake routine task cycle duration in milliseconds */
constexpr uint16_t brake_routine_cycle = 3U;

/*! \brief brake update callback typedef */
typedef void (*brake_update_hook_callback)(void);

/*! \brief return codes for the module functions */
enum BrakeReturnCode {
    BRAKE_RC_OK,           /*!< Function executed succesfully */
    BRAKE_RC_NULL_POINTER, /*!< An argument was a null pointer */
    BRAKE_RC_ERROR,        /*!< Function executed with an error */
};

/*!
 * \brief Structure to collect all the newest read values from the sensors
 */
struct BrakeHandler {
    float pedal_travel;           /*!< Newest pedal brake travel percentage */
    float front_pressure;         /*!< Newest front brake pressure value */
    float rear_pressure;          /*!< Newest rear brake pressure value */
    float front_pressure_voltage; /*!< Newest front brake pressure sensor voltage */
    float rear_pressure_voltage;  /*!< Newest rear brake pressure sensor voltage */
    brake_update_hook_callback update_hook;
};

#endif //BRAKE_H
