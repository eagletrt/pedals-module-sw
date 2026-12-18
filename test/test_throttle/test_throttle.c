#include "unity.h"
#include "fff.h"
#include "throttle-api.h"
#include "eagletrt-api.h"

DEFINE_FFF_GLOBALS;

FAKE_VALUE_FUNC(enum ThrottleReturnCode, test_start_timer);
FAKE_VALUE_FUNC(enum ThrottleReturnCode, test_stop_timer);
FAKE_VOID_FUNC(test_update_hook);

extern struct ThrottleHandler throttle_handler;

static float expected_travel(float percentage) {
    percentage = EAGLETRT_API_CLAMP(percentage, 0.05F, 0.95F);
    return eagletrt_api_normalize(percentage, 0.05F, 0.95F);
}

static void feed_pedals(float apps1, float apps2) {
    throttle_api_update_pedal_values(apps1, apps2);
    throttle_api_routine_task(0U);
}

void setUp(void) {
    RESET_FAKE(test_start_timer);
    RESET_FAKE(test_stop_timer);
    RESET_FAKE(test_update_hook);
    FFF_RESET_HISTORY();

    TEST_ASSERT_EQUAL(THROTTLE_RC_OK,
                      throttle_api_init(test_start_timer, test_stop_timer, test_update_hook));
}

void test_throttle_init_wires_all_callbacks(void) {
    TEST_ASSERT_EQUAL(THROTTLE_RC_OK,
                      throttle_api_init(test_start_timer, test_stop_timer, test_update_hook));
    TEST_ASSERT_EQUAL_PTR(test_start_timer, throttle_handler.start_timer);
    TEST_ASSERT_EQUAL_PTR(test_stop_timer, throttle_handler.stop_timer);
    TEST_ASSERT_EQUAL_PTR(test_update_hook, throttle_handler.update_hook);
    TEST_ASSERT_EQUAL_FLOAT(0.0F, throttle_api_get_travel_percentage());
    TEST_ASSERT_EQUAL(THROTTLE_STATUS_OK, throttle_api_get_status());
}

void test_throttle_init_rejects_each_null_callback(void) {
    TEST_ASSERT_EQUAL(THROTTLE_RC_NULL_POINTER,
                      throttle_api_init(NULL, test_stop_timer, test_update_hook));
    TEST_ASSERT_EQUAL(THROTTLE_RC_NULL_POINTER,
                      throttle_api_init(test_start_timer, NULL, test_update_hook));
    TEST_ASSERT_EQUAL(THROTTLE_RC_NULL_POINTER,
                      throttle_api_init(test_start_timer, test_stop_timer, NULL));
}

void test_throttle_stores_apps_values_and_hook_is_called(void) {
    throttle_api_update_pedal_values(0.25F, 0.75F);
    TEST_ASSERT_EQUAL_FLOAT(0.25F, throttle_api_get_apps(THROTTLE_ID_APPS_1));
    TEST_ASSERT_EQUAL_FLOAT(0.75F, throttle_api_get_apps(THROTTLE_ID_APPS_2));
    TEST_ASSERT_EQUAL_FLOAT(THROTTLE_ERROR_VALUE, throttle_api_get_apps(THROTTLE_ID_COUNT));

    throttle_api_routine_task(0U);
    TEST_ASSERT_EQUAL_UINT(1U, test_update_hook_fake.call_count);
}

void test_throttle_valid_pair_updates_travel_with_deadzone(void) {
    feed_pedals(0.50F, 0.50F);
    TEST_ASSERT_EQUAL_FLOAT(expected_travel(0.50F), throttle_api_get_travel_percentage());
    TEST_ASSERT_EQUAL(THROTTLE_STATUS_OK, throttle_api_get_status());
    TEST_ASSERT_EQUAL_UINT(0U, test_start_timer_fake.call_count);
    TEST_ASSERT_EQUAL_UINT(0U, test_stop_timer_fake.call_count);

    feed_pedals(0.02F, 0.02F);
    TEST_ASSERT_EQUAL_FLOAT(expected_travel(0.02F), throttle_api_get_travel_percentage());

    feed_pedals(1.00F, 1.00F);
    TEST_ASSERT_EQUAL_FLOAT(expected_travel(1.00F), throttle_api_get_travel_percentage());
}

void test_throttle_deviation_starts_timer_and_enters_recoverable(void) {
    feed_pedals(0.50F, 0.50F);
    const float previous = throttle_api_get_travel_percentage();

    feed_pedals(0.20F, 0.40F);
    TEST_ASSERT_EQUAL(THROTTLE_STATUS_IMPLAUSIBILITY_RECOVERABLE, throttle_api_get_status());
    TEST_ASSERT_EQUAL_UINT(1U, test_start_timer_fake.call_count);
    TEST_ASSERT_EQUAL_FLOAT(previous, throttle_api_get_travel_percentage());
}

void test_throttle_error_sentinel_starts_timer_and_enters_recoverable(void) {
    feed_pedals(0.50F, 0.50F);
    const float previous = throttle_api_get_travel_percentage();

    feed_pedals(THROTTLE_ERROR_VALUE, 0.50F);
    TEST_ASSERT_EQUAL(THROTTLE_STATUS_IMPLAUSIBILITY_RECOVERABLE, throttle_api_get_status());
    TEST_ASSERT_EQUAL_UINT(1U, test_start_timer_fake.call_count);
    TEST_ASSERT_EQUAL_FLOAT(previous, throttle_api_get_travel_percentage());
}

void test_throttle_start_timer_failure_enters_callback_error(void) {
    feed_pedals(0.50F, 0.50F);
    const float previous = throttle_api_get_travel_percentage();
    test_start_timer_fake.return_val = THROTTLE_RC_CALLBACK_FAILURE;

    feed_pedals(0.20F, 0.40F);
    TEST_ASSERT_EQUAL(THROTTLE_STATUS_CALLBACK_ERROR, throttle_api_get_status());
    TEST_ASSERT_EQUAL_FLOAT(previous, throttle_api_get_travel_percentage());
    TEST_ASSERT_EQUAL_UINT(1U, test_start_timer_fake.call_count);
}

void test_throttle_recoverable_invalid_pair_stays_recoverable(void) {
    feed_pedals(0.20F, 0.40F);
    TEST_ASSERT_EQUAL(THROTTLE_STATUS_IMPLAUSIBILITY_RECOVERABLE, throttle_api_get_status());
    TEST_ASSERT_EQUAL_UINT(1U, test_start_timer_fake.call_count);

    feed_pedals(0.20F, 0.45F);
    TEST_ASSERT_EQUAL(THROTTLE_STATUS_IMPLAUSIBILITY_RECOVERABLE, throttle_api_get_status());
    TEST_ASSERT_EQUAL_UINT(1U, test_start_timer_fake.call_count);
    TEST_ASSERT_EQUAL_UINT(0U, test_stop_timer_fake.call_count);
}

void test_throttle_recoverable_valid_pair_returns_to_ok(void) {
    feed_pedals(0.20F, 0.40F);
    TEST_ASSERT_EQUAL(THROTTLE_STATUS_IMPLAUSIBILITY_RECOVERABLE, throttle_api_get_status());

    feed_pedals(0.60F, 0.62F);
    TEST_ASSERT_EQUAL(THROTTLE_STATUS_OK, throttle_api_get_status());
    TEST_ASSERT_EQUAL_FLOAT(expected_travel(0.61F), throttle_api_get_travel_percentage());
    TEST_ASSERT_EQUAL_UINT(1U, test_stop_timer_fake.call_count);
}

void test_throttle_stop_timer_failure_enters_callback_error(void) {
    feed_pedals(0.20F, 0.40F);
    const float previous = throttle_api_get_travel_percentage();
    test_stop_timer_fake.return_val = THROTTLE_RC_CALLBACK_FAILURE;

    feed_pedals(0.60F, 0.62F);
    TEST_ASSERT_EQUAL(THROTTLE_STATUS_CALLBACK_ERROR, throttle_api_get_status());
    TEST_ASSERT_EQUAL_FLOAT(previous, throttle_api_get_travel_percentage());
    TEST_ASSERT_EQUAL_UINT(1U, test_stop_timer_fake.call_count);
}

void test_throttle_timeout_enters_terminal_implausibility_error(void) {
    feed_pedals(0.50F, 0.50F);
    const float previous = throttle_api_get_travel_percentage();

    throttle_api_implausibility_timeout_trigger();
    feed_pedals(0.60F, 0.60F);
    TEST_ASSERT_EQUAL(THROTTLE_STATUS_IMPLAUSIBILITY_ERROR, throttle_api_get_status());
    TEST_ASSERT_EQUAL_FLOAT(previous, throttle_api_get_travel_percentage());

    feed_pedals(0.80F, 0.80F);
    TEST_ASSERT_EQUAL(THROTTLE_STATUS_IMPLAUSIBILITY_ERROR, throttle_api_get_status());
    TEST_ASSERT_EQUAL_FLOAT(previous, throttle_api_get_travel_percentage());
}

void test_throttle_callback_error_is_terminal(void) {
    feed_pedals(0.50F, 0.50F);
    const float previous = throttle_api_get_travel_percentage();
    test_start_timer_fake.return_val = THROTTLE_RC_CALLBACK_FAILURE;
    feed_pedals(0.20F, 0.40F);
    TEST_ASSERT_EQUAL(THROTTLE_STATUS_CALLBACK_ERROR, throttle_api_get_status());

    feed_pedals(0.60F, 0.60F);
    TEST_ASSERT_EQUAL(THROTTLE_STATUS_CALLBACK_ERROR, throttle_api_get_status());
    TEST_ASSERT_EQUAL_FLOAT(previous, throttle_api_get_travel_percentage());
    TEST_ASSERT_EQUAL_UINT(0U, test_stop_timer_fake.call_count);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_throttle_init_wires_all_callbacks);
    RUN_TEST(test_throttle_init_rejects_each_null_callback);
    RUN_TEST(test_throttle_stores_apps_values_and_hook_is_called);
    RUN_TEST(test_throttle_valid_pair_updates_travel_with_deadzone);
    RUN_TEST(test_throttle_deviation_starts_timer_and_enters_recoverable);
    RUN_TEST(test_throttle_error_sentinel_starts_timer_and_enters_recoverable);
    RUN_TEST(test_throttle_start_timer_failure_enters_callback_error);
    RUN_TEST(test_throttle_recoverable_invalid_pair_stays_recoverable);
    RUN_TEST(test_throttle_recoverable_valid_pair_returns_to_ok);
    RUN_TEST(test_throttle_stop_timer_failure_enters_callback_error);
    RUN_TEST(test_throttle_timeout_enters_terminal_implausibility_error);
    RUN_TEST(test_throttle_callback_error_is_terminal);
    return UNITY_END();
}
