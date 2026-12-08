/*!
 * \file bootloader-api.h
 * \author Matteo Grande [mattwexx2929@gmail.com]
 * \date 2026-11-19
 * \brief Implementation of the APIs of the pedals fsm module
 */

#include "pedals-fsm-api.h"
#include "eagletrt-fsm-api.h"

#include "eagletrt-api.h"
#include "can-communications-api.h"
#include "bootloader-api.h"
#include "post-api.h"
#include "scheduler-api.h"

/*! \brief Private Module FSMHandler */
EAGLETRT_STATIC struct FSMHandler pedals_fsm_handler;

EAGLETRT_STATIC enum SchedulerTaskName idle_tasks[] = {
    SCHEDULER_TASK_PEDALS_FSM_RUN,
    SCHEDULER_TASK_CAN_COMMUNICATION_PROCESS_TX,
    SCHEDULER_TASK_CAN_COMMUNICATION_PROCESS_RX,
    SCHEDULER_TASK_IDENTITY_SEND_PEDALS_VERSION,
    SCHEDULER_TASK_IDENTITY_SEND_PEDALS_VERSION_INFO,
    SCHEDULER_TASK_IDENTITY_SEND_PEDALS_FSM,
    SCHEDULER_TASK_IDENTITY_SEND_LIBCAN_VERSION,
    SCHEDULER_TASK_IDENTITY_SEND_LIBCAN_VERSION_INFO,
    SCHEDULER_TASK_THROTTLE_ROUTINE,
    SCHEDULER_TASK_THROTTLE_SEND_STATUS,
    SCHEDULER_TASK_THROTTLE_SEND_VOLTAGES,
    SCHEDULER_TASK_BRAKE_ROUTINE,
    SCHEDULER_TASK_BRAKE_SEND_STATUS,
    SCHEDULER_TASK_BOTS_ROUTINE,
};

EAGLETRT_STATIC enum SchedulerTaskName flash_tasks[] = {
    SCHEDULER_TASK_PEDALS_FSM_RUN,
    SCHEDULER_TASK_CAN_COMMUNICATION_PROCESS_TX,
    SCHEDULER_TASK_CAN_COMMUNICATION_PROCESS_RX,
    SCHEDULER_TASK_IDENTITY_SEND_PEDALS_FSM,
};

EAGLETRT_STATIC enum SchedulerTaskName error_tasks[] = {
    SCHEDULER_TASK_PEDALS_FSM_RUN,
    SCHEDULER_TASK_CAN_COMMUNICATION_PROCESS_TX,
    SCHEDULER_TASK_IDENTITY_SEND_PEDALS_FSM,
};

/*!
 * \defgroup FSMTaskHelpers
 * \{
 */

/*! \brief enable all tasks */
EAGLETRT_STATIC void prv_fsm_enable_tasks(void) {
    for (enum SchedulerTaskName task_id = 0; task_id < SCHEDULER_TASKS_COUNT; task_id++) {
        scheduler_api_enable_task(task_id);
    }
}

/*!
 * \brief FSM bulk enable of specified `tasks`
 *
 * \param tasks List of tasks to be enabled
 * \param task_count Lenght of the task list
 */
EAGLETRT_STATIC void prv_fsm_tasks_set(enum SchedulerTaskName *tasks, size_t task_count) {
    if (task_count == 0 || tasks == nullptr) {
        return;
    }

    for (enum SchedulerTaskName task_id = 0; task_id < SCHEDULER_TASKS_COUNT; task_id++) {
        scheduler_api_pause_task(task_id);
    }

    for (size_t i = 0; i < task_count; i++) {
        scheduler_api_enable_task(tasks[i]);
    }
}

/*! \} */

/*!
 * \defgroup FSMRoutines
 * \{
 */

/*! \brief FSM init state routine */
EAGLETRT_STATIC void prv_fsm_routine_init(void *data) {
    struct PostInit *init_struct = (struct PostInit *)data;
    if (post_api_init(init_struct) != POST_RC_OK) {
        fsm_api_transition_to(&pedals_fsm_handler, FSM_STATE_ERROR);
    }
}

/*! \brief FSM idle state routine */
EAGLETRT_STATIC void prv_fsm_routine_idle(void *data) {
    EAGLETRT_API_UNUSED(data);

    if (bootloader_api_is_flashing()) {
        fsm_api_transition_to(&pedals_fsm_handler, FSM_STATE_FLASH);
    }
}

/*! \brief FSM flash state routine */
EAGLETRT_STATIC void prv_fsm_routine_flash(void *data) {
    EAGLETRT_API_UNUSED(data);

    if (bootloader_api_is_timedout()) {
        fsm_api_transition_to(&pedals_fsm_handler, FSM_STATE_IDLE);
    }
}

/*! \brief FSM error state routine */
EAGLETRT_STATIC void prv_fsm_routine_error(void *data) {
    EAGLETRT_API_UNUSED(data);
}

/*! \} */

/*!
 * \defgroup FSMTransitions
 * \{
 */

/*! \brief FSM transition callback from init to idle */
EAGLETRT_STATIC void prv_fsm_init_to_idle(void *data) {
    EAGLETRT_API_UNUSED(data);
    prv_fsm_enable_tasks();
}

/*! \brief FSM transition callback from idle to flash */
EAGLETRT_STATIC void prv_fsm_idle_to_flash(void *data) {
    EAGLETRT_API_UNUSED(data);
    prv_fsm_tasks_set(flash_tasks, (sizeof(flash_tasks) / sizeof(flash_tasks[0])));
    bootloader_api_watchdog_restart();
}

/*! \brief FSM transition callback from flash to idle */
EAGLETRT_STATIC void prv_fsm_flash_to_idle(void *data) {
    EAGLETRT_API_UNUSED(data);
    prv_fsm_tasks_set(idle_tasks, (sizeof(idle_tasks) / sizeof(idle_tasks[0])));
    bootloader_api_set_flashing(false);
}

/*! \brief FSM transition callback from any state to error */
EAGLETRT_STATIC void prv_fsm_to_error(void *data) {
    EAGLETRT_API_UNUSED(data);
    prv_fsm_tasks_set(error_tasks, (sizeof(error_tasks) / sizeof(error_tasks[0])));
}

/*! \} */

/*! \brief FSM transitions from init */
const struct Transition fsm_init_transitions[] = {
    { .to = FSM_STATE_IDLE,  .function = prv_fsm_init_to_idle },
    { .to = FSM_STATE_ERROR, .function = prv_fsm_to_error     },
};
/*! \brief FSM transitions from idle */
const struct Transition fsm_idle_transitions[] = {
    { .to = FSM_STATE_FLASH, .function = prv_fsm_idle_to_flash },
    { .to = FSM_STATE_ERROR, .function = prv_fsm_to_error      },
};
/*! \brief FSM transitions from flash */
const struct Transition fsm_flash_transitions[] = {
    { .to = FSM_STATE_IDLE,  .function = prv_fsm_flash_to_idle },
    { .to = FSM_STATE_ERROR, .function = prv_fsm_to_error      },
};

/*! \brief FSM possible states */
const struct State pedals_fsm_states[] = {
    {
     .id = FSM_STATE_INIT,
     .function = prv_fsm_routine_init,
     .next_default = FSM_STATE_IDLE,
     .transitions = fsm_init_transitions,
     .num_transitions = EAGLETRT_FSM_TRANSITION_LEN(fsm_init_transitions),
     },

    {
     .id = FSM_STATE_IDLE,
     .function = prv_fsm_routine_idle,
     .next_default = FSM_STATE_IDLE,
     .transitions = fsm_idle_transitions,
     .num_transitions = EAGLETRT_FSM_TRANSITION_LEN(fsm_idle_transitions),
     },
    {
     .id = FSM_STATE_FLASH,
     .function = prv_fsm_routine_flash,
     .next_default = FSM_STATE_FLASH,
     .transitions = fsm_flash_transitions,
     .num_transitions = EAGLETRT_FSM_TRANSITION_LEN(fsm_flash_transitions),
     },

    {
     .id = FSM_STATE_ERROR,
     .function = prv_fsm_routine_error,
     .next_default = FSM_STATE_ERROR,
     .transitions = nullptr,
     .num_transitions = 0,
     },
};

enum FSMReturnCode pedals_fsm_api_init(void) {
    return fsm_api_init(&pedals_fsm_handler, pedals_fsm_states, FSM_STATE_COUNT, FSM_STATE_INIT);
}

enum FSMReturnCode pedals_fsm_api_run_state(void *data) {
    return fsm_api_run_state(&pedals_fsm_handler, data);
}

enum FSMReturnCode pedals_fsm_api_transition_to(enum FSMStateID state_id) {
    // If the fsm wants to go in ERROR and someone else require a different
    // state from ERROR the fsm gives precedence to ERROR
    if (pedals_fsm_handler.requested_state == FSM_STATE_ERROR && state_id != FSM_STATE_ERROR) {
        return FSM_RC_INVALID_TRANSITION;
    }
    return fsm_api_transition_to(&pedals_fsm_handler, FSM_STATE_ERROR);
}

enum FSMStateID pedals_fsm_api_get_state(void) {
    return fsm_api_get_state(&pedals_fsm_handler);
}

void pedals_fsm_run_task(uint8_t task_id) {
    EAGLETRT_API_UNUSED(task_id);
    pedals_fsm_api_run_state(nullptr);
}
