#include "brake-api.h"
#include "can-communications-api.h"
#include "can-primary-api.h"
#include "bots-api.h"
#include "eagletrt-api.h"
#include "eagletrt.h"

EAGLETRT_STATIC struct BrakeHandler brake_handler;

enum BrakeReturnCode brake_api_init(brake_update_hook_callback update_hook) {
    if (update_hook == nullptr) {
        return BRAKE_RC_ERROR;
    }

    brake_handler.update_hook = update_hook;

    return BRAKE_RC_OK;
}

void brake_api_set_pedal_travel_percentage(float percentage) {
    if (percentage > -0.05F && percentage < 1.05F) {
        percentage = EAGLETRT_API_CLAMP(percentage, 0.0F, 1.0F);
        //percentage = -1.0F;
    } else if (percentage < -0.05F || percentage > 1.05F) {
        percentage = -1.0F;
    }
    brake_handler.pedal_travel = percentage;
}

void brake_api_set_front_pressure(float pressure) {
    brake_handler.front_pressure = pressure;
}

void brake_api_set_rear_pressure(float pressure) {
    brake_handler.rear_pressure = pressure;
}

void brake_api_set_pressure_voltages(float front, float rear) {
    brake_handler.front_pressure_voltage = front;
    brake_handler.rear_pressure_voltage = rear;
}

float brake_api_get_front_pressure_voltage(void) {
    return brake_handler.front_pressure_voltage;
}

float brake_api_get_rear_pressure_voltage(void) {
    return brake_handler.rear_pressure_voltage;
}

float brake_api_get_pedal_travel_percentage(void) {
    return brake_handler.pedal_travel;
}

float brake_api_get_front_pressure(void) {
    return brake_handler.front_pressure;
}

float brake_api_get_rear_pressure(void) {
    return brake_handler.rear_pressure;
}

void brake_api_routine_task(uint8_t task_id) {
    EAGLETRT_API_UNUSED(task_id);

    brake_handler.update_hook();
}

void brake_api_send_status_task(uint8_t task_id) {
    EAGLETRT_API_UNUSED(task_id);

    struct CanCommunicationFrame frame = {
        .id = CAN_PRIMARY_MESSAGE_FRAME_ID_PEDALSBRAKE,
        .length = can_primary_byte_size_pedalsbrake
    };
    union CanPrimaryMessage data = {
        .pedalsbrake.pressure_fl = brake_handler.front_pressure,
        .pedalsbrake.pressure_fr = brake_handler.front_pressure,
        .pedalsbrake.pressure_rl = brake_handler.rear_pressure,
        .pedalsbrake.pressure_rr = brake_handler.rear_pressure,
        .pedalsbrake.travel = brake_handler.pedal_travel,
        .pedalsbrake.bots_voltage = bots_api_get_voltage(),
    };

    EAGLETRT_API_UNUSED(
        can_primary_api_serialize_from_id(
            CAN_PRIMARY_MESSAGE_FRAME_ID_PEDALSBRAKE,
            &data,
            frame.data));
    can_communications_api_add_to_tx_buffer(&frame);
}
