#include "unity.h"
#include "brake-api.h"

static unsigned int update_hook_count;

static void update_hook(void) {
    ++update_hook_count;
}

void setUp(void) {
    update_hook_count = 0U;
    TEST_ASSERT_EQUAL(BRAKE_RC_OK, brake_api_init(update_hook));
}

void test_brake_init_rejects_null_callback(void) {
    TEST_ASSERT_EQUAL(BRAKE_RC_ERROR, brake_api_init(NULL));
}

void test_brake_travel_accepts_range_and_clamps_tolerance(void) {
    brake_api_set_pedal_travel_percentage(0.3F);
    TEST_ASSERT_EQUAL_FLOAT(0.3F, brake_api_get_pedal_travel_percentage());

    brake_api_set_pedal_travel_percentage(-0.02F);
    TEST_ASSERT_EQUAL_FLOAT(0.0F, brake_api_get_pedal_travel_percentage());

    brake_api_set_pedal_travel_percentage(1.02F);
    TEST_ASSERT_EQUAL_FLOAT(1.0F, brake_api_get_pedal_travel_percentage());

    brake_api_set_pedal_travel_percentage(0.0F);
    TEST_ASSERT_EQUAL_FLOAT(0.0F, brake_api_get_pedal_travel_percentage());

    brake_api_set_pedal_travel_percentage(1.0F);
    TEST_ASSERT_EQUAL_FLOAT(1.0F, brake_api_get_pedal_travel_percentage());
}

void test_brake_travel_out_of_range_becomes_error_value(void) {
    brake_api_set_pedal_travel_percentage(1.2F);
    TEST_ASSERT_EQUAL_FLOAT(-1.0F, brake_api_get_pedal_travel_percentage());

    brake_api_set_pedal_travel_percentage(-0.8F);
    TEST_ASSERT_EQUAL_FLOAT(-1.0F, brake_api_get_pedal_travel_percentage());
}

void test_brake_pressures_are_stored_independently(void) {
    brake_api_set_front_pressure(12.5F);
    brake_api_set_rear_pressure(7.25F);

    TEST_ASSERT_EQUAL_FLOAT(12.5F, brake_api_get_front_pressure());
    TEST_ASSERT_EQUAL_FLOAT(7.25F, brake_api_get_rear_pressure());
}

void test_brake_pressure_voltages_are_stored_independently(void) {
    brake_api_set_pressure_voltages(2.5F, 3.75F);

    TEST_ASSERT_EQUAL_FLOAT(2.5F, brake_api_get_front_pressure_voltage());
    TEST_ASSERT_EQUAL_FLOAT(3.75F, brake_api_get_rear_pressure_voltage());
}

void test_brake_routine_calls_update_hook(void) {
    brake_api_routine_task(0U);
    TEST_ASSERT_EQUAL_UINT(1U, update_hook_count);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_brake_init_rejects_null_callback);
    RUN_TEST(test_brake_travel_accepts_range_and_clamps_tolerance);
    RUN_TEST(test_brake_travel_out_of_range_becomes_error_value);
    RUN_TEST(test_brake_pressures_are_stored_independently);
    RUN_TEST(test_brake_pressure_voltages_are_stored_independently);
    RUN_TEST(test_brake_routine_calls_update_hook);
    return UNITY_END();
}
