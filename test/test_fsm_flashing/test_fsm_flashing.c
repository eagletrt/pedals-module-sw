#include "unity.h"

#include "bootloader-api.h"
#include "bootloader.h"
#include "can-communications-api.h"
#include "can-communications-router-api.h"
#include "can-primary.h"
#include "pedals-fsm-api.h"
#include "post.h"
#include "scheduler-api.h"
#include "throttle.h"

static uint32_t current_tick;
static unsigned int reboot_count;

static uint32_t get_tick(void) {
    return current_tick;
}

static void on_reboot(void) {
    ++reboot_count;
}

static void update_hook(void) {
}

static enum ThrottleReturnCode timer_callback(void) {
    return THROTTLE_RC_OK;
}

static enum CanCommunicationReturnCode send_frame(const struct CanCommunicationFrame *frame) {
    TEST_ASSERT_NOT_NULL(frame);
    return CAN_COMMUNICATION_RC_OK;
}

static struct PostInit valid_post_init(void) {
    const struct PostInit init = {
        .start_timer = timer_callback,
        .stop_timer = timer_callback,
        .config = {
                   .send = send_frame,
                   .on_receive = can_communications_router_api_receive_primary,
                   },
        .throttle_update_hook = update_hook,
        .brake_update_hook = update_hook,
        .bots_update_hook = update_hook,
        .get_tick = get_tick,
        .reboot = on_reboot,
    };
    return init;
}

static void start_machine(void) {
    TEST_ASSERT_EQUAL(FSM_RC_OK, pedals_fsm_api_init());
}

static void enter_idle(void) {
    start_machine();
    struct PostInit init = valid_post_init();
    TEST_ASSERT_EQUAL(FSM_RC_OK, pedals_fsm_api_run_state(&init));
    TEST_ASSERT_EQUAL(FSM_STATE_IDLE, pedals_fsm_api_get_state());
}

static void receive_frame(uint32_t id, uint8_t length) {
    const struct CanCommunicationFrame frame = {
        .id = id,
        .length = length,
        .data = { 0U },
    };
    TEST_ASSERT_EQUAL(CAN_COMMUNICATION_RC_OK,
                      can_communications_api_add_to_rx_buffer(&frame));
    TEST_ASSERT_EQUAL(CAN_COMMUNICATION_RC_OK, can_communications_api_process_rx());
}

static void enter_flash(void) {
    enter_idle();
    receive_frame(BOOTLOADER_CAN_FLASH_ID_MIN, 1U);
    TEST_ASSERT_EQUAL(FSM_RC_OK, pedals_fsm_api_run_state(NULL));
    TEST_ASSERT_EQUAL(FSM_STATE_FLASH, pedals_fsm_api_get_state());
}

static void assert_task_state(uint8_t task_id, enum TaskState expected) {
    struct Task task;
    TEST_ASSERT_EQUAL(TASKS_RC_OK, scheduler_api_get_task(task_id, &task));
    TEST_ASSERT_EQUAL(expected, task.state);
}

static void expect_init_error(const struct PostInit *init) {
    start_machine();
    TEST_ASSERT_EQUAL(FSM_RC_OK, pedals_fsm_api_run_state((void *)init));
    TEST_ASSERT_EQUAL(FSM_STATE_ERROR, pedals_fsm_api_get_state());
}

void setUp(void) {
    current_tick = 0U;
    reboot_count = 0U;
    TEST_ASSERT_EQUAL(SCHEDULER_RC_OK, scheduler_api_init(get_tick));
}

void test_fsm_starts_in_init_state(void) {
    start_machine();
    TEST_ASSERT_EQUAL(FSM_STATE_INIT, pedals_fsm_api_get_state());
}

void test_valid_configuration_reaches_idle_and_enables_all_tasks(void) {
    enter_idle();
    TEST_ASSERT_EQUAL_UINT(0U, reboot_count);

    for (uint8_t task_id = 0U; task_id < SCHEDULER_TASKS_COUNT; ++task_id) {
        assert_task_state(task_id, TASKS_STATE_ENABLED);
    }
}

void test_null_configuration_reaches_terminal_error(void) {
    expect_init_error(NULL);
    TEST_ASSERT_EQUAL(FSM_RC_OK, pedals_fsm_api_run_state(NULL));
    TEST_ASSERT_EQUAL(FSM_STATE_ERROR, pedals_fsm_api_get_state());
}

void test_invalid_configuration_reaches_error(void) {
    struct PostInit init = valid_post_init();
    init.start_timer = NULL;
    expect_init_error(&init);

    init = valid_post_init();
    init.stop_timer = NULL;
    expect_init_error(&init);

    init = valid_post_init();
    init.throttle_update_hook = NULL;
    expect_init_error(&init);

    init = valid_post_init();
    init.brake_update_hook = NULL;
    expect_init_error(&init);

    init = valid_post_init();
    init.bots_update_hook = NULL;
    expect_init_error(&init);

    init = valid_post_init();
    init.config.send = NULL;
    expect_init_error(&init);

    init = valid_post_init();
    init.config.on_receive = NULL;
    expect_init_error(&init);

    init = valid_post_init();
    init.reboot = NULL;
    expect_init_error(&init);
}

void test_idle_enters_flash_on_flash_frame_and_switches_tasks(void) {
    enter_idle();
    receive_frame(BOOTLOADER_CAN_FLASH_ID_MIN, 1U);
    TEST_ASSERT_TRUE(bootloader_api_is_flashing());

    TEST_ASSERT_EQUAL(FSM_RC_OK, pedals_fsm_api_run_state(NULL));
    TEST_ASSERT_EQUAL(FSM_STATE_FLASH, pedals_fsm_api_get_state());

    assert_task_state(SCHEDULER_TASK_PEDALS_FSM_RUN, TASKS_STATE_ENABLED);
    assert_task_state(SCHEDULER_TASK_CAN_COMMUNICATION_PROCESS_TX, TASKS_STATE_ENABLED);
    assert_task_state(SCHEDULER_TASK_CAN_COMMUNICATION_PROCESS_RX, TASKS_STATE_ENABLED);
    assert_task_state(SCHEDULER_TASK_IDENTITY_SEND_PEDALS_FSM, TASKS_STATE_ENABLED);
    assert_task_state(SCHEDULER_TASK_IDENTITY_SEND_PEDALS_VERSION, TASKS_STATE_PAUSED);
    assert_task_state(SCHEDULER_TASK_THROTTLE_ROUTINE, TASKS_STATE_PAUSED);
    assert_task_state(SCHEDULER_TASK_THROTTLE_SEND_STATUS, TASKS_STATE_PAUSED);
    assert_task_state(SCHEDULER_TASK_BOTS_ROUTINE, TASKS_STATE_PAUSED);
}

void test_flash_returns_to_idle_on_watchdog_timeout_and_restores_tasks(void) {
    enter_flash();

    current_tick += BOOTLOADER_INACTIVITY_TIMEOUT_MS;
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK, scheduler_api_watchdogs_routine());
    TEST_ASSERT_TRUE(bootloader_api_is_timedout());

    TEST_ASSERT_EQUAL(FSM_RC_OK, pedals_fsm_api_run_state(NULL));
    TEST_ASSERT_EQUAL(FSM_STATE_IDLE, pedals_fsm_api_get_state());
    TEST_ASSERT_FALSE(bootloader_api_is_flashing());

    for (uint8_t task_id = 0U; task_id < SCHEDULER_TASKS_COUNT; ++task_id) {
        assert_task_state(task_id, TASKS_STATE_ENABLED);
    }
}

void test_flash_frames_rearm_watchdog_before_timeout(void) {
    enter_flash();

    current_tick += BOOTLOADER_INACTIVITY_TIMEOUT_MS - 1U;
    receive_frame(BOOTLOADER_CAN_FLASH_ID_MAX, 1U);
    TEST_ASSERT_EQUAL(FSM_RC_OK, pedals_fsm_api_run_state(NULL));
    TEST_ASSERT_EQUAL(FSM_STATE_FLASH, pedals_fsm_api_get_state());

    current_tick += BOOTLOADER_INACTIVITY_TIMEOUT_MS - 1U;
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK, scheduler_api_watchdogs_routine());
    TEST_ASSERT_FALSE(bootloader_api_is_timedout());
    TEST_ASSERT_EQUAL(FSM_RC_OK, pedals_fsm_api_run_state(NULL));
    TEST_ASSERT_EQUAL(FSM_STATE_FLASH, pedals_fsm_api_get_state());

    current_tick += 1U;
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK, scheduler_api_watchdogs_routine());
    TEST_ASSERT_TRUE(bootloader_api_is_timedout());
    TEST_ASSERT_EQUAL(FSM_RC_OK, pedals_fsm_api_run_state(NULL));
    TEST_ASSERT_EQUAL(FSM_STATE_IDLE, pedals_fsm_api_get_state());
}

void test_local_flashing_frame_reboots_without_leaving_current_state(void) {
    enter_idle();
    receive_frame(CAN_PRIMARY_MESSAGE_FRAME_ID_PEDALSFLASHINGRX,
                  can_primary_byte_size_pedalsflashingrx);
    TEST_ASSERT_EQUAL_UINT(1U, reboot_count);
    TEST_ASSERT_EQUAL(FSM_RC_OK, pedals_fsm_api_run_state(NULL));
    TEST_ASSERT_EQUAL(FSM_STATE_IDLE, pedals_fsm_api_get_state());

    enter_flash();
    const unsigned int reboots_before = reboot_count;
    receive_frame(CAN_PRIMARY_MESSAGE_FRAME_ID_PEDALSFLASHINGRX,
                  can_primary_byte_size_pedalsflashingrx);
    TEST_ASSERT_EQUAL_UINT(reboots_before + 1U, reboot_count);
    TEST_ASSERT_EQUAL(FSM_RC_OK, pedals_fsm_api_run_state(NULL));
    TEST_ASSERT_EQUAL(FSM_STATE_FLASH, pedals_fsm_api_get_state());
}

void test_error_state_is_terminal_and_uses_error_tasks(void) {
    start_machine();
    TEST_ASSERT_EQUAL(FSM_RC_OK, pedals_fsm_api_run_state(NULL));
    TEST_ASSERT_EQUAL(FSM_STATE_ERROR, pedals_fsm_api_get_state());

    assert_task_state(SCHEDULER_TASK_PEDALS_FSM_RUN, TASKS_STATE_ENABLED);
    assert_task_state(SCHEDULER_TASK_CAN_COMMUNICATION_PROCESS_TX, TASKS_STATE_ENABLED);
    assert_task_state(SCHEDULER_TASK_IDENTITY_SEND_PEDALS_FSM, TASKS_STATE_ENABLED);
    assert_task_state(SCHEDULER_TASK_CAN_COMMUNICATION_PROCESS_RX, TASKS_STATE_DISABLED);
    assert_task_state(SCHEDULER_TASK_THROTTLE_ROUTINE, TASKS_STATE_DISABLED);

    current_tick += 100U;
    TEST_ASSERT_EQUAL(FSM_RC_OK, pedals_fsm_api_run_state(NULL));
    TEST_ASSERT_EQUAL(FSM_STATE_ERROR, pedals_fsm_api_get_state());
}

void test_transition_api_rejects_unavailable_and_invalid_states(void) {
    start_machine();

    TEST_ASSERT_EQUAL(FSM_RC_INVALID_TRANSITION,
                      pedals_fsm_api_transition_to(FSM_STATE_FLASH));
    TEST_ASSERT_EQUAL(FSM_STATE_INIT, pedals_fsm_api_get_state());

    TEST_ASSERT_EQUAL(FSM_RC_INVALID_STATE,
                      pedals_fsm_api_transition_to(FSM_STATE_COUNT));
    TEST_ASSERT_EQUAL(FSM_STATE_INIT, pedals_fsm_api_get_state());
}

void test_transition_to_flash_takes_effect_on_next_run(void) {
    enter_idle();

    TEST_ASSERT_EQUAL(FSM_RC_OK, pedals_fsm_api_transition_to(FSM_STATE_FLASH));
    TEST_ASSERT_EQUAL(FSM_STATE_IDLE, pedals_fsm_api_get_state());

    TEST_ASSERT_EQUAL(FSM_RC_OK, pedals_fsm_api_run_state(NULL));
    TEST_ASSERT_EQUAL(FSM_STATE_FLASH, pedals_fsm_api_get_state());
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_fsm_starts_in_init_state);
    RUN_TEST(test_valid_configuration_reaches_idle_and_enables_all_tasks);
    RUN_TEST(test_null_configuration_reaches_terminal_error);
    RUN_TEST(test_invalid_configuration_reaches_error);
    RUN_TEST(test_idle_enters_flash_on_flash_frame_and_switches_tasks);
    RUN_TEST(test_flash_returns_to_idle_on_watchdog_timeout_and_restores_tasks);
    RUN_TEST(test_flash_frames_rearm_watchdog_before_timeout);
    RUN_TEST(test_local_flashing_frame_reboots_without_leaving_current_state);
    RUN_TEST(test_error_state_is_terminal_and_uses_error_tasks);
    RUN_TEST(test_transition_api_rejects_unavailable_and_invalid_states);
    RUN_TEST(test_transition_to_flash_takes_effect_on_next_run);
    return UNITY_END();
}
