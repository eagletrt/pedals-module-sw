#include "unity.h"
#include "can-communications-router-api.h"
#include "can-communications.h"
#include "can-primary.h"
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

static void init_system(void) {
    current_tick = 0U;
    reboot_count = 0U;
    TEST_ASSERT_EQUAL(SCHEDULER_RC_OK, scheduler_api_init(get_tick));
    TEST_ASSERT_EQUAL(BOOTLOADER_RC_OK, bootloader_api_init(on_reboot));
}

static enum CanCommunicationReturnCode receive_primary(uint32_t id, uint8_t length) {
    const struct CanCommunicationFrame frame = {
        .id = id,
        .length = length,
        .data = { 0U },
    };
    return can_communications_router_api_receive_primary(&frame);
}

void setUp(void) {
    init_system();
}

void test_router_rejects_null_frame(void) {
    TEST_ASSERT_EQUAL(CAN_COMMUNICATION_RC_NULL_POINTER,
                      can_communications_router_api_receive_primary(NULL));
    TEST_ASSERT_FALSE(bootloader_api_is_flashing());
    TEST_ASSERT_EQUAL_UINT(0U, reboot_count);
}

void test_router_rejects_invalid_can_id(void) {
    TEST_ASSERT_EQUAL(CAN_COMMUNICATION_RC_INVALID_NETWORK, receive_primary(0x7FEU, 1U));
    TEST_ASSERT_FALSE(bootloader_api_is_flashing());
    TEST_ASSERT_EQUAL_UINT(0U, reboot_count);
}

void test_router_ignores_valid_frame_outside_flash_range(void) {
    TEST_ASSERT_EQUAL(CAN_COMMUNICATION_RC_OK,
                      receive_primary(CAN_PRIMARY_MESSAGE_FRAME_ID_PEDALSTHROTTLE,
                                      can_primary_byte_size_pedalsthrottle));
    TEST_ASSERT_FALSE(bootloader_api_is_flashing());
    TEST_ASSERT_FALSE(bootloader_api_is_timedout());
    TEST_ASSERT_EQUAL_UINT(0U, reboot_count);
}

void test_router_flash_range_is_inclusive(void) {
    const uint32_t limits[] = { BOOTLOADER_CAN_FLASH_ID_MIN, BOOTLOADER_CAN_FLASH_ID_MAX };

    for (size_t i = 0U; i < sizeof(limits) / sizeof(limits[0]); ++i) {
        init_system();
        TEST_ASSERT_EQUAL(CAN_COMMUNICATION_RC_OK, receive_primary(limits[i], 1U));
        TEST_ASSERT_TRUE(bootloader_api_is_flashing());
        TEST_ASSERT_FALSE(bootloader_api_is_timedout());
        TEST_ASSERT_EQUAL_UINT(0U, reboot_count);
    }
}

void test_router_flash_frame_pets_watchdog(void) {
    TEST_ASSERT_EQUAL(BOOTLOADER_RC_OK, bootloader_api_watchdog_restart());

    current_tick = 400U;
    TEST_ASSERT_EQUAL(CAN_COMMUNICATION_RC_OK, receive_primary(BOOTLOADER_CAN_FLASH_ID_MIN, 1U));
    TEST_ASSERT_TRUE(bootloader_api_is_flashing());

    current_tick = 899U;
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK, scheduler_api_watchdogs_routine());
    TEST_ASSERT_FALSE(bootloader_api_is_timedout());

    current_tick = 900U;
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK, scheduler_api_watchdogs_routine());
    TEST_ASSERT_TRUE(bootloader_api_is_timedout());
}

void test_router_unrelated_frame_does_not_pet_watchdog(void) {
    TEST_ASSERT_EQUAL(BOOTLOADER_RC_OK, bootloader_api_watchdog_restart());

    current_tick = 400U;
    TEST_ASSERT_EQUAL(CAN_COMMUNICATION_RC_OK,
                      receive_primary(CAN_PRIMARY_MESSAGE_FRAME_ID_PEDALSTHROTTLE,
                                      can_primary_byte_size_pedalsthrottle));
    current_tick = BOOTLOADER_INACTIVITY_TIMEOUT_MS;
    TEST_ASSERT_EQUAL(WATCHDOG_RC_OK, scheduler_api_watchdogs_routine());
    TEST_ASSERT_TRUE(bootloader_api_is_timedout());
}

void test_router_local_flashing_frame_requests_reboot(void) {
    TEST_ASSERT_EQUAL(CAN_COMMUNICATION_RC_OK,
                      receive_primary(CAN_PRIMARY_MESSAGE_FRAME_ID_PEDALSFLASHINGRX,
                                      can_primary_byte_size_pedalsflashingrx));
    TEST_ASSERT_FALSE(bootloader_api_is_flashing());
    TEST_ASSERT_EQUAL_UINT(1U, reboot_count);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_router_rejects_null_frame);
    RUN_TEST(test_router_rejects_invalid_can_id);
    RUN_TEST(test_router_ignores_valid_frame_outside_flash_range);
    RUN_TEST(test_router_flash_range_is_inclusive);
    RUN_TEST(test_router_flash_frame_pets_watchdog);
    RUN_TEST(test_router_unrelated_frame_does_not_pet_watchdog);
    RUN_TEST(test_router_local_flashing_frame_requests_reboot);
    return UNITY_END();
}
