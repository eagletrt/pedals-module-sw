#include "unity.h"
#include "sensing-api.h"
#include "sensing.h"
#include "throttle-api.h"
#include "throttle.h"
#include "brake-api.h"
#include "brake.h"
#include "bots-api.h"

extern struct SensingHandler sensing_handler;
extern struct ThrottleHandler throttle_handler;

static void dummy_hook(void) {
}

static enum ThrottleReturnCode dummy_timer(void) {
    return THROTTLE_RC_OK;
}

static void init_modules(void) {
    TEST_ASSERT_EQUAL(BRAKE_RC_OK, brake_api_init(dummy_hook));
    TEST_ASSERT_EQUAL(BOTS_RC_OK, bots_api_init(dummy_hook));
    TEST_ASSERT_EQUAL(THROTTLE_RC_OK, throttle_api_init(dummy_timer, dummy_timer, dummy_hook));
    TEST_ASSERT_EQUAL(SENSING_RC_OK, sensing_api_init());
}

void setUp(void) {
    init_modules();
}

void test_sensing_init_populates_default_limits(void) {
    TEST_ASSERT_EQUAL_FLOAT(3.47F, sensing_handler.lower_limit[SENSING_CHANNEL_APPS_1]);
    TEST_ASSERT_EQUAL_FLOAT(5.0F, sensing_handler.higher_limit[SENSING_CHANNEL_APPS_1]);
    TEST_ASSERT_EQUAL_FLOAT(1.36F, sensing_handler.lower_limit[SENSING_CHANNEL_APPS_2]);
    TEST_ASSERT_EQUAL_FLOAT(3.0F, sensing_handler.higher_limit[SENSING_CHANNEL_APPS_2]);
    TEST_ASSERT_EQUAL_FLOAT(2.6F, sensing_handler.lower_limit[SENSING_CHANNEL_BPPS]);
    TEST_ASSERT_EQUAL_FLOAT(3.7F, sensing_handler.higher_limit[SENSING_CHANNEL_BPPS]);
    TEST_ASSERT_EQUAL_FLOAT(0.5F, sensing_handler.lower_limit[SENSING_CHANNEL_BSPS_FRONT]);
    TEST_ASSERT_EQUAL_FLOAT(0.5F, sensing_handler.lower_limit[SENSING_CHANNEL_BSPS_REAR]);
    TEST_ASSERT_EQUAL_FLOAT(4.5F, sensing_handler.higher_limit[SENSING_CHANNEL_BSPS_FRONT]);
    TEST_ASSERT_EQUAL_FLOAT(4.5F, sensing_handler.higher_limit[SENSING_CHANNEL_BSPS_REAR]);
}

void test_sensing_set_raw_voltages_rejects_null_and_preserves_values(void) {
    float initial[SENSING_CHANNELS_COUNT] = {
        [SENSING_CHANNEL_SENSE_5V] = 5.1F,
        [SENSING_CHANNEL_BSPS_FRONT] = 1.1F,
        [SENSING_CHANNEL_BSPS_REAR] = 1.2F,
        [SENSING_CHANNEL_BOTS] = 1.3F,
        [SENSING_CHANNEL_BPPS] = 1.4F,
        [SENSING_CHANNEL_APPS_3] = 1.5F,
        [SENSING_CHANNEL_APPS_2] = 2.2F,
        [SENSING_CHANNEL_APPS_1] = 4.4F,
    };
    TEST_ASSERT_EQUAL(SENSING_RC_OK, sensing_api_set_raw_voltages(initial));

    TEST_ASSERT_EQUAL(SENSING_RC_NULL_POINTER, sensing_api_set_raw_voltages(NULL));

    for (enum SensingChannel channel = 0; channel < SENSING_CHANNELS_COUNT; ++channel) {
        TEST_ASSERT_EQUAL_FLOAT(initial[channel], sensing_api_get_raw_voltage(channel));
    }
}

void test_sensing_set_raw_voltages_copies_every_channel(void) {
    float voltages[SENSING_CHANNELS_COUNT] = {
        5.01F, 1.02F, 1.03F, 1.04F, 1.05F, 2.06F, 2.07F, 4.08F,
    };

    TEST_ASSERT_EQUAL(SENSING_RC_OK, sensing_api_set_raw_voltages(voltages));

    for (enum SensingChannel channel = 0; channel < SENSING_CHANNELS_COUNT; ++channel) {
        TEST_ASSERT_EQUAL_FLOAT(voltages[channel], sensing_api_get_raw_voltage(channel));
    }
    TEST_ASSERT_EQUAL_FLOAT(0.0F, sensing_api_get_raw_voltage(SENSING_CHANNELS_COUNT));
}

void test_sensing_update_apps_forwards_raw_voltages_and_normalized_travel(void) {
    float voltages[SENSING_CHANNELS_COUNT] = { 0 };
    voltages[SENSING_CHANNEL_APPS_1] = 4.235F;
    voltages[SENSING_CHANNEL_APPS_2] = 2.18F;
    TEST_ASSERT_EQUAL(SENSING_RC_OK, sensing_api_set_raw_voltages(voltages));

    sensing_api_update_apps();

    TEST_ASSERT_EQUAL_FLOAT(4.235F, throttle_handler.apps_voltages[THROTTLE_ID_APPS_1]);
    TEST_ASSERT_EQUAL_FLOAT(2.18F, throttle_handler.apps_voltages[THROTTLE_ID_APPS_2]);
    TEST_ASSERT_EQUAL_FLOAT(0.5F, throttle_api_get_apps(THROTTLE_ID_APPS_1));
    TEST_ASSERT_EQUAL_FLOAT(0.5F, throttle_api_get_apps(THROTTLE_ID_APPS_2));
}

void test_sensing_update_apps_maps_limits_to_zero_and_one(void) {
    float voltages[SENSING_CHANNELS_COUNT] = { 0 };

    voltages[SENSING_CHANNEL_APPS_1] = 3.47F;
    voltages[SENSING_CHANNEL_APPS_2] = 1.36F;
    TEST_ASSERT_EQUAL(SENSING_RC_OK, sensing_api_set_raw_voltages(voltages));
    sensing_api_update_apps();
    TEST_ASSERT_EQUAL_FLOAT(0.0F, throttle_api_get_apps(THROTTLE_ID_APPS_1));
    TEST_ASSERT_EQUAL_FLOAT(0.0F, throttle_api_get_apps(THROTTLE_ID_APPS_2));

    voltages[SENSING_CHANNEL_APPS_1] = 5.0F;
    voltages[SENSING_CHANNEL_APPS_2] = 3.0F;
    TEST_ASSERT_EQUAL(SENSING_RC_OK, sensing_api_set_raw_voltages(voltages));
    sensing_api_update_apps();
    TEST_ASSERT_EQUAL_FLOAT(1.0F, throttle_api_get_apps(THROTTLE_ID_APPS_1));
    TEST_ASSERT_EQUAL_FLOAT(1.0F, throttle_api_get_apps(THROTTLE_ID_APPS_2));
}

void test_sensing_update_apps_clamps_out_of_range_voltages(void) {
    float voltages[SENSING_CHANNELS_COUNT] = { 0 };

    voltages[SENSING_CHANNEL_APPS_1] = 3.0F;
    voltages[SENSING_CHANNEL_APPS_2] = 3.5F;
    TEST_ASSERT_EQUAL(SENSING_RC_OK, sensing_api_set_raw_voltages(voltages));
    sensing_api_update_apps();
    TEST_ASSERT_EQUAL_FLOAT(0.0F, throttle_api_get_apps(THROTTLE_ID_APPS_1));
    TEST_ASSERT_EQUAL_FLOAT(1.0F, throttle_api_get_apps(THROTTLE_ID_APPS_2));
    TEST_ASSERT_EQUAL_FLOAT(3.0F, throttle_handler.apps_voltages[THROTTLE_ID_APPS_1]);
    TEST_ASSERT_EQUAL_FLOAT(3.5F, throttle_handler.apps_voltages[THROTTLE_ID_APPS_2]);
}

void test_sensing_update_brake_forwards_voltages_and_maps_pressures(void) {
    float voltages[SENSING_CHANNELS_COUNT] = { 0 };

    voltages[SENSING_CHANNEL_BSPS_FRONT] = 0.5F;
    voltages[SENSING_CHANNEL_BSPS_REAR] = 4.5F;
    TEST_ASSERT_EQUAL(SENSING_RC_OK, sensing_api_set_raw_voltages(voltages));
    sensing_api_update_brake();
    TEST_ASSERT_EQUAL_FLOAT(0.5F, brake_api_get_front_pressure_voltage());
    TEST_ASSERT_EQUAL_FLOAT(4.5F, brake_api_get_rear_pressure_voltage());
    TEST_ASSERT_EQUAL_FLOAT(0.0F, brake_api_get_front_pressure());
    TEST_ASSERT_EQUAL_FLOAT(100.0F, brake_api_get_rear_pressure());

    voltages[SENSING_CHANNEL_BSPS_FRONT] = 2.5F;
    voltages[SENSING_CHANNEL_BSPS_REAR] = 3.0F;
    TEST_ASSERT_EQUAL(SENSING_RC_OK, sensing_api_set_raw_voltages(voltages));
    sensing_api_update_brake();
    TEST_ASSERT_EQUAL_FLOAT(2.5F, brake_api_get_front_pressure_voltage());
    TEST_ASSERT_EQUAL_FLOAT(3.0F, brake_api_get_rear_pressure_voltage());
    TEST_ASSERT_EQUAL_FLOAT(50.0F, brake_api_get_front_pressure());
    TEST_ASSERT_EQUAL_FLOAT(62.5F, brake_api_get_rear_pressure());
}

void test_sensing_update_bots_forwards_raw_voltage(void) {
    float voltages[SENSING_CHANNELS_COUNT] = { 0 };
    voltages[SENSING_CHANNEL_BOTS] = 0.5F;
    TEST_ASSERT_EQUAL(SENSING_RC_OK, sensing_api_set_raw_voltages(voltages));

    sensing_api_update_bots();
    TEST_ASSERT_EQUAL_FLOAT(0.5F, bots_api_get_voltage());
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_sensing_init_populates_default_limits);
    RUN_TEST(test_sensing_set_raw_voltages_rejects_null_and_preserves_values);
    RUN_TEST(test_sensing_set_raw_voltages_copies_every_channel);
    RUN_TEST(test_sensing_update_apps_forwards_raw_voltages_and_normalized_travel);
    RUN_TEST(test_sensing_update_apps_maps_limits_to_zero_and_one);
    RUN_TEST(test_sensing_update_apps_clamps_out_of_range_voltages);
    RUN_TEST(test_sensing_update_brake_forwards_voltages_and_maps_pressures);
    RUN_TEST(test_sensing_update_bots_forwards_raw_voltage);
    return UNITY_END();
}
