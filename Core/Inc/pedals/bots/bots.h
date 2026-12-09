#ifndef BOTS_H
#define BOTS_H

//TODO: make this part of the brake module (this should not be his own module)

#include <stdint.h>

/*! \brief bots routine task cycle duration in milliseconds */
constexpr uint16_t bots_routine_cycle = 5U;

/*! \brief bots threshold voltage trigger value */
constexpr float bots_threshold_voltage_triggered = 0.5F;

/*! \brief bots update callback typedef */
typedef void (*bots_update_hook_callback)(void);

/*! \brief return codes for the module functions */
enum BotsReturnCode {
    BOTS_RC_OK = 0,       /*!< Function executed succesfully */
    BOTS_RC_NULL_POINTER, /*!< An argument was a null pointer */
    BOTS_RC_ERROR,        /*!< Function executed with an error */
};

/*! \brief Structure to handle module state */
struct BotsHandler {
    float voltage;                         /*!< */
    bots_update_hook_callback update_hook; /*!< update callback */
};

#endif // BOTS_H
