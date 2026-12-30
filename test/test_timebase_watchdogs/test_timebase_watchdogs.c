#include "unity.h"
#include "timebase/timebase-api.h"
#include "watchdogs/watchdogs-api.h"

#include <string.h>

static struct TimebaseHandler timebase;
static struct WatchdogHandler watchdogs;
static struct Watchdog watchdog_a;
static struct Watchdog watchdog_b;
static unsigned int callback_a_count;
static unsigned int callback_b_count;

static void callback_a(void) {
    ++callback_a_count;
}

static void callback_b(void) {
    ++callback_b_count;
}

static uint32_t get_tick(void) {
    return timebase_get_tick(&timebase);
}

static enum WatchdogReturnCode advance_time(uint32_t milliseconds) {
    for (uint32_t i = 0U; i < milliseconds; ++i) {
        const enum TimebaseReturnCode rc = timebase_inc_tick(&timebase);
        if (rc != TIMEBASE_RC_OK) {
            return WATCHDOG_RC_ERROR;
        }
    }
    return watchdogs_api_routine(&watchdogs);
}

void setUp(void) {
    memset(&watchdog_a, 0, sizeof(watchdog_a));
    memset(&watchdog_b, 0, sizeof(watchdog_b));
    callback_a_count = 0U;
    callback_b_count = 0U;

    TEST_ASSERT_EQUAL(TIMEBASE_RC_OK, timebase_api_init(&timebase, 1U));
    TEST_ASSERT_EQUAL(TIMEBASE_RC_OK, timebase_set_enable(&timebase, true));
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK, watchdogs_api_init_pool(&watchdogs, get_tick));
}

void test_timebase_tick_and_time_are_shared_with_watchdogs(void) {
    TEST_ASSERT_EQUAL_UINT32(0U, timebase_get_tick(&timebase));
    TEST_ASSERT_EQUAL_UINT32(0U, timebase_get_time(&timebase));
    TEST_ASSERT_EQUAL_UINT32(1U, timebase_get_resolution(&timebase));

    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK, advance_time(5U));

    TEST_ASSERT_EQUAL_UINT32(5U, timebase_get_tick(&timebase));
    TEST_ASSERT_EQUAL_UINT32(5U, timebase_get_time(&timebase));
}

void test_multiple_watchdogs_share_the_scheduler(void) {
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK,
                      watchdogs_api_init_watchdog(&watchdog_a, 3U, callback_a));
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK,
                      watchdogs_api_init_watchdog(&watchdog_b, 5U, callback_b));
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK,
                      watchdogs_api_watchdog_start(&watchdogs, &watchdog_a));
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK,
                      watchdogs_api_watchdog_start(&watchdogs, &watchdog_b));

    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK, advance_time(3U));
    TEST_ASSERT_EQUAL_UINT(1U, callback_a_count);
    TEST_ASSERT_EQUAL_UINT(0U, callback_b_count);
    TEST_ASSERT_TRUE(watchdogs_api_watchdog_is_timed_out(&watchdog_a));
    TEST_ASSERT_TRUE(watchdogs_api_watchdog_is_running(&watchdog_b));

    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK, advance_time(2U));
    TEST_ASSERT_EQUAL_UINT(1U, callback_b_count);
    TEST_ASSERT_TRUE(watchdogs_api_watchdog_is_timed_out(&watchdog_b));
}

void test_restart_rearms_a_timed_out_watchdog(void) {
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK,
                      watchdogs_api_init_watchdog(&watchdog_a, 2U, callback_a));
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK,
                      watchdogs_api_watchdog_start(&watchdogs, &watchdog_a));
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK, advance_time(2U));
    TEST_ASSERT_EQUAL_UINT(1U, callback_a_count);
    TEST_ASSERT_TRUE(watchdogs_api_watchdog_is_timed_out(&watchdog_a));

    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK,
                      watchdogs_api_watchdog_restart(&watchdogs, &watchdog_a));
    TEST_ASSERT_TRUE(watchdogs_api_watchdog_is_running(&watchdog_a));

    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK, advance_time(1U));
    TEST_ASSERT_EQUAL_UINT(1U, callback_a_count);
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK, advance_time(1U));
    TEST_ASSERT_EQUAL_UINT(2U, callback_a_count);
}

void test_pet_and_stop_use_the_shared_current_tick(void) {
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK,
                      watchdogs_api_init_watchdog(&watchdog_a, 4U, callback_a));
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK,
                      watchdogs_api_watchdog_start(&watchdogs, &watchdog_a));
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK, advance_time(3U));

    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK,
                      watchdogs_api_watchdog_pet(&watchdogs, &watchdog_a));
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK, advance_time(3U));
    TEST_ASSERT_EQUAL_UINT(0U, callback_a_count);

    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK,
                      watchdogs_api_watchdog_stop(&watchdogs, &watchdog_a));
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK, advance_time(4U));
    TEST_ASSERT_EQUAL_UINT(0U, callback_a_count);
    TEST_ASSERT_FALSE(watchdogs_api_watchdog_is_running(&watchdog_a));
}

void test_watchdog_init_rejects_invalid_arguments(void) {
    TEST_ASSERT_EQUAL(WATCHDOG_RC_NULL_POINTER,
                      watchdogs_api_init_watchdog(NULL, 1U, callback_a));
    TEST_ASSERT_EQUAL(WATCHDOG_RC_NULL_POINTER,
                      watchdogs_api_init_watchdog(&watchdog_a, 1U, NULL));
    TEST_ASSERT_EQUAL(WATCHDOG_RC_ERROR,
                      watchdogs_api_init_watchdog(&watchdog_a, 0U, callback_a));

    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK,
                      watchdogs_api_init_watchdog(&watchdog_a, 1U, callback_a));
    TEST_ASSERT_EQUAL(WATCHDOG_RC_ERROR,
                      watchdogs_api_init_watchdog(&watchdog_a, 1U, callback_a));
}

void test_reset_clears_timeout_without_restarting_watchdog(void) {
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK,
                      watchdogs_api_init_watchdog(&watchdog_a, 2U, callback_a));
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK,
                      watchdogs_api_watchdog_start(&watchdogs, &watchdog_a));
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK, advance_time(2U));
    TEST_ASSERT_TRUE(watchdogs_api_watchdog_is_timed_out(&watchdog_a));
    TEST_ASSERT_EQUAL_UINT(1U, callback_a_count);

    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK,
                      watchdogs_api_watchdog_reset(&watchdogs, &watchdog_a));
    TEST_ASSERT_FALSE(watchdogs_api_watchdog_is_timed_out(&watchdog_a));
    TEST_ASSERT_FALSE(watchdogs_api_watchdog_is_running(&watchdog_a));
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK, advance_time(4U));
    TEST_ASSERT_EQUAL_UINT(1U, callback_a_count);

    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK,
                      watchdogs_api_watchdog_start(&watchdogs, &watchdog_a));
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK, advance_time(1U));
    TEST_ASSERT_EQUAL_UINT(1U, callback_a_count);
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK, advance_time(1U));
    TEST_ASSERT_EQUAL_UINT(2U, callback_a_count);
}

void test_reset_stops_only_selected_watchdog_and_is_repeatable(void) {
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK,
                      watchdogs_api_init_watchdog(&watchdog_a, 3U, callback_a));
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK,
                      watchdogs_api_init_watchdog(&watchdog_b, 5U, callback_b));
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK,
                      watchdogs_api_watchdog_start(&watchdogs, &watchdog_a));
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK,
                      watchdogs_api_watchdog_start(&watchdogs, &watchdog_b));
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK, advance_time(1U));

    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK,
                      watchdogs_api_watchdog_reset(&watchdogs, &watchdog_a));
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK,
                      watchdogs_api_watchdog_reset(&watchdogs, &watchdog_a));
    TEST_ASSERT_FALSE(watchdogs_api_watchdog_is_running(&watchdog_a));
    TEST_ASSERT_FALSE(watchdogs_api_watchdog_is_timed_out(&watchdog_a));
    TEST_ASSERT_TRUE(watchdogs_api_watchdog_is_running(&watchdog_b));

    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK, advance_time(4U));
    TEST_ASSERT_EQUAL_UINT(0U, callback_a_count);
    TEST_ASSERT_EQUAL_UINT(1U, callback_b_count);
}

void test_reset_rejects_null_and_uninitialized_watchdogs(void) {
    TEST_ASSERT_EQUAL(WATCHDOG_RC_NULL_POINTER,
                      watchdogs_api_watchdog_reset(&watchdogs, NULL));
    TEST_ASSERT_EQUAL(WATCHDOG_RC_NULL_POINTER,
                      watchdogs_api_watchdog_reset(NULL, &watchdog_a));
    TEST_ASSERT_EQUAL(WATCHDOG_RC_UNINITIALIZED,
                      watchdogs_api_watchdog_reset(&watchdogs, &watchdog_a));
}

void test_start_reads_current_tick_without_routine_update(void) {
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK,
                      watchdogs_api_init_watchdog(&watchdog_a, 3U, callback_a));
    for (uint32_t i = 0U; i < 5U; ++i) {
        TEST_ASSERT_EQUAL(TIMEBASE_RC_OK, timebase_inc_tick(&timebase));
    }

    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK,
                      watchdogs_api_watchdog_start(&watchdogs, &watchdog_a));
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK, watchdogs_api_routine(&watchdogs));
    TEST_ASSERT_EQUAL_UINT(0U, callback_a_count);

    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK, advance_time(2U));
    TEST_ASSERT_EQUAL_UINT(0U, callback_a_count);
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK, advance_time(1U));
    TEST_ASSERT_EQUAL_UINT(1U, callback_a_count);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_timebase_tick_and_time_are_shared_with_watchdogs);
    RUN_TEST(test_multiple_watchdogs_share_the_scheduler);
    RUN_TEST(test_restart_rearms_a_timed_out_watchdog);
    RUN_TEST(test_pet_and_stop_use_the_shared_current_tick);
    RUN_TEST(test_watchdog_init_rejects_invalid_arguments);
    RUN_TEST(test_reset_clears_timeout_without_restarting_watchdog);
    RUN_TEST(test_reset_stops_only_selected_watchdog_and_is_repeatable);
    RUN_TEST(test_reset_rejects_null_and_uninitialized_watchdogs);
    RUN_TEST(test_start_reads_current_tick_without_routine_update);
    return UNITY_END();
}
