#include "unity.h"
#include "bots-api.h"

#include <stdbool.h>

static unsigned int update_hook_count;

static void update_hook(void) {
    ++update_hook_count;
}

void setUp(void) {
    update_hook_count = 0U;
    TEST_ASSERT_EQUAL(BOTS_RC_OK, bots_api_init(update_hook));
}

void test_bots_init_rejects_null_callback(void) {
    TEST_ASSERT_EQUAL(BOTS_RC_NULL_POINTER, bots_api_init(NULL));
}

void test_bots_init_resets_voltage(void) {
    bots_api_set_voltage(12.0F);
    TEST_ASSERT_EQUAL(BOTS_RC_OK, bots_api_init(update_hook));
    TEST_ASSERT_EQUAL_FLOAT(0.0F, bots_api_get_voltage());
}

void test_bots_set_and_get_voltage(void) {
    bots_api_set_voltage(5.0F);
    TEST_ASSERT_EQUAL_FLOAT(5.0F, bots_api_get_voltage());
}

void test_bots_is_not_triggered_at_or_above_threshold(void) {
    bots_api_set_voltage(bots_threshold_voltage_triggered);
    TEST_ASSERT_FALSE(bots_api_is_triggered());

    bots_api_set_voltage(24.0F);
    TEST_ASSERT_FALSE(bots_api_is_triggered());
}

void test_bots_is_triggered_below_threshold(void) {
    bots_api_set_voltage(bots_threshold_voltage_triggered - 0.01F);
    TEST_ASSERT_TRUE(bots_api_is_triggered());
}

void test_bots_routine_calls_update_hook(void) {
    bots_api_routine_task(0U);
    TEST_ASSERT_EQUAL_UINT(1U, update_hook_count);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_bots_init_rejects_null_callback);
    RUN_TEST(test_bots_init_resets_voltage);
    RUN_TEST(test_bots_set_and_get_voltage);
    RUN_TEST(test_bots_is_not_triggered_at_or_above_threshold);
    RUN_TEST(test_bots_is_triggered_below_threshold);
    RUN_TEST(test_bots_routine_calls_update_hook);
    return UNITY_END();
}
