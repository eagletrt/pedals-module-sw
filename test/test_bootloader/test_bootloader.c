#include "unity.h"
#include "bootloader-api.h"
#include "scheduler-api.h"

static uint32_t current_tick;
static unsigned int reboot_count;

static uint32_t get_tick(void) {
    return current_tick;
}

static void on_reboot(void) {
    ++reboot_count;
}

static void advance_time(uint32_t milliseconds) {
    current_tick += milliseconds;
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK, scheduler_api_watchdogs_routine());
}

void setUp(void) {
    current_tick = 0U;
    reboot_count = 0U;
    TEST_ASSERT_EQUAL(SCHEDULER_RC_OK, scheduler_api_init(get_tick));
    TEST_ASSERT_EQUAL(BOOTLOADER_RC_OK, bootloader_api_init(on_reboot));
}

void test_bootloader_init_rejects_null_reboot_callback(void) {
    TEST_ASSERT_EQUAL(BOOTLOADER_RC_NULL_POINTER, bootloader_api_init(NULL));
}

void test_bootloader_init_starts_idle_and_not_timed_out(void) {
    TEST_ASSERT_FALSE(bootloader_api_is_flashing());
    TEST_ASSERT_FALSE(bootloader_api_is_timedout());
}

void test_bootloader_set_flashing_updates_state(void) {
    TEST_ASSERT_EQUAL(BOOTLOADER_RC_OK, bootloader_api_set_flashing(true));
    TEST_ASSERT_TRUE(bootloader_api_is_flashing());

    TEST_ASSERT_EQUAL(BOOTLOADER_RC_OK, bootloader_api_set_flashing(false));
    TEST_ASSERT_FALSE(bootloader_api_is_flashing());
}

void test_bootloader_reboot_requires_and_calls_callback(void) {
    TEST_ASSERT_EQUAL(BOOTLOADER_RC_OK, bootloader_api_reboot());
    TEST_ASSERT_EQUAL_UINT(1U, reboot_count);

    TEST_ASSERT_EQUAL(BOOTLOADER_RC_NULL_POINTER, bootloader_api_init(NULL));
    TEST_ASSERT_EQUAL(BOOTLOADER_RC_NULL_POINTER, bootloader_api_reboot());
    TEST_ASSERT_EQUAL_UINT(1U, reboot_count);
}

void test_bootloader_reinit_clears_flags(void) {
    TEST_ASSERT_EQUAL(BOOTLOADER_RC_OK, bootloader_api_set_flashing(true));
    TEST_ASSERT_EQUAL(BOOTLOADER_RC_OK, bootloader_api_watchdog_restart());
    advance_time(BOOTLOADER_INACTIVITY_TIMEOUT_MS);
    TEST_ASSERT_TRUE(bootloader_api_is_flashing());
    TEST_ASSERT_TRUE(bootloader_api_is_timedout());

    TEST_ASSERT_EQUAL(BOOTLOADER_RC_OK, bootloader_api_init(on_reboot));
    TEST_ASSERT_FALSE(bootloader_api_is_flashing());
    TEST_ASSERT_FALSE(bootloader_api_is_timedout());
}

void test_bootloader_watchdog_pet_requires_running_watchdog(void) {
    TEST_ASSERT_EQUAL(BOOTLOADER_RC_ERROR, bootloader_api_watchdog_pet());
    TEST_ASSERT_EQUAL(BOOTLOADER_RC_OK, bootloader_api_watchdog_restart());
    TEST_ASSERT_EQUAL(BOOTLOADER_RC_OK, bootloader_api_watchdog_pet());
}

void test_bootloader_watchdog_times_out_at_exact_deadline(void) {
    TEST_ASSERT_EQUAL(BOOTLOADER_RC_OK, bootloader_api_watchdog_restart());

    advance_time(BOOTLOADER_INACTIVITY_TIMEOUT_MS - 1U);
    TEST_ASSERT_FALSE(bootloader_api_is_timedout());

    advance_time(1U);
    TEST_ASSERT_TRUE(bootloader_api_is_timedout());
}

void test_bootloader_pet_rearms_watchdog_from_current_tick(void) {
    TEST_ASSERT_EQUAL(BOOTLOADER_RC_OK, bootloader_api_watchdog_restart());

    advance_time(300U);
    TEST_ASSERT_EQUAL(BOOTLOADER_RC_OK, bootloader_api_watchdog_pet());

    advance_time(BOOTLOADER_INACTIVITY_TIMEOUT_MS - 1U);
    TEST_ASSERT_FALSE(bootloader_api_is_timedout());

    advance_time(1U);
    TEST_ASSERT_TRUE(bootloader_api_is_timedout());
}

void test_bootloader_restart_clears_timed_out_state_and_reschedules(void) {
    TEST_ASSERT_EQUAL(BOOTLOADER_RC_OK, bootloader_api_watchdog_restart());
    advance_time(BOOTLOADER_INACTIVITY_TIMEOUT_MS);
    TEST_ASSERT_TRUE(bootloader_api_is_timedout());

    TEST_ASSERT_EQUAL(BOOTLOADER_RC_OK, bootloader_api_watchdog_restart());
    TEST_ASSERT_FALSE(bootloader_api_is_timedout());

    advance_time(BOOTLOADER_INACTIVITY_TIMEOUT_MS - 1U);
    TEST_ASSERT_FALSE(bootloader_api_is_timedout());

    advance_time(1U);
    TEST_ASSERT_TRUE(bootloader_api_is_timedout());
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_bootloader_init_rejects_null_reboot_callback);
    RUN_TEST(test_bootloader_init_starts_idle_and_not_timed_out);
    RUN_TEST(test_bootloader_set_flashing_updates_state);
    RUN_TEST(test_bootloader_reboot_requires_and_calls_callback);
    RUN_TEST(test_bootloader_reinit_clears_flags);
    RUN_TEST(test_bootloader_watchdog_pet_requires_running_watchdog);
    RUN_TEST(test_bootloader_watchdog_times_out_at_exact_deadline);
    RUN_TEST(test_bootloader_pet_rearms_watchdog_from_current_tick);
    RUN_TEST(test_bootloader_restart_clears_timed_out_state_and_reschedules);
    return UNITY_END();
}
