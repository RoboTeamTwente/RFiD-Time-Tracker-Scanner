#include <stdio.h>
#include <string.h>
#include "unity.h"
#include "config_manager.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_err.h"

// --- Mock .env values for the test environment ---
// These must match what set_default_fields expects.
#define WIFI_SSID "TEST_SSID"
#define WIFI_PASSWORD "TEST_PASSWORD"
#define SERVER_URL "http://test.url/api"
// -------------------------------------------------

// This function is called before each test case.
void setUp(void)
{
    // A clean slate is non-negotiable. This erases the NVS partition
    // to ensure no state leaks between tests.
    TEST_ASSERT_EQUAL(ESP_OK, nvs_flash_erase());
    TEST_ASSERT_EQUAL(ESP_OK, nvs_flash_init());
}

// This function is called after each test case.
void tearDown(void)
{
    // De-initialize NVS to release resources.
    nvs_flash_deinit();
}

// --- Test Group for config_manager_init ---

static void test_init_on_first_boot_works_as_expected(void)
{
    // Arrange: setUp() has already created the "first boot" state by erasing NVS.

    // Act: Call init(). This should trigger the default setup.
    TEST_ASSERT_EQUAL(ESP_OK, config_manager_init());

    // Assert: Verify that all default fields were written correctly.
    char buffer[128];
    size_t len = sizeof(buffer);
    TEST_ASSERT_EQUAL(ESP_OK, config_manager_get_value("wifi_ssid", buffer, &len));
    TEST_ASSERT_EQUAL_STRING(WIFI_SSID, buffer);

    len = sizeof(buffer);
    TEST_ASSERT_EQUAL(ESP_OK, config_manager_get_value("wifi_pass", buffer, &len));
    TEST_ASSERT_EQUAL_STRING(WIFI_PASSWORD, buffer);
    
    len = sizeof(buffer);
    TEST_ASSERT_EQUAL(ESP_OK, config_manager_get_value("server_url", buffer, &len));
    TEST_ASSERT_EQUAL_STRING(SERVER_URL, buffer);

    // Assert: Verify the "setup_complete" flag was set internally.
    // We do this by opening NVS directly, as this is an internal implementation detail.
    nvs_handle_t nvs_handle;
    TEST_ASSERT_EQUAL(ESP_OK, nvs_open("app_config", NVS_READONLY, &nvs_handle));
    uint8_t setup_complete = 0;
    TEST_ASSERT_EQUAL(ESP_OK, nvs_get_u8(nvs_handle, "setup_complete", &setup_complete));
    TEST_ASSERT_EQUAL_UINT8(1, setup_complete);
    nvs_close(nvs_handle);
}

static void test_init_on_subsequent_boot_does_not_overwrite_data(void)
{
    // Arrange:
    // 1. Run the first boot sequence.
    TEST_ASSERT_EQUAL(ESP_OK, config_manager_init());
    // 2. Modify a value to simulate user configuration.
    const char* new_ssid = "MyCustomSSID";
    TEST_ASSERT_EQUAL(ESP_OK, config_manager_set_value("wifi_ssid", new_ssid));

    // Act: Simulate a reboot by calling init() again.
    TEST_ASSERT_EQUAL(ESP_OK, config_manager_init());

    // Assert: Verify our custom value was NOT overwritten by the default.
    char buffer[128];
    size_t len = sizeof(buffer);
    TEST_ASSERT_EQUAL(ESP_OK, config_manager_get_value("wifi_ssid", buffer, &len));
    TEST_ASSERT_EQUAL_STRING(new_ssid, buffer);
}

// --- Test Group for config_manager_get_value ---

static void test_get_value_key_not_found(void)
{
    TEST_ASSERT_EQUAL(ESP_OK, config_manager_init());
    char buffer[128];
    size_t len = sizeof(buffer);
    // Try to get a key that was never set.
    TEST_ASSERT_EQUAL(ESP_ERR_NVS_NOT_FOUND, config_manager_get_value("non_existent_key", buffer, &len));
}

static void test_get_value_key_too_long(void)
{
    char buffer[128];
    size_t len = sizeof(buffer);
    // Key "1234567890123456" is 16 chars long, exceeding the 15 char limit.
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, config_manager_get_value("1234567890123456", buffer, &len));
}

static void test_get_value_buffer_too_small(void)
{
    TEST_ASSERT_EQUAL(ESP_OK, config_manager_init());
    const char* key = "test_key";
    const char* value = "this_is_a_long_value";
    TEST_ASSERT_EQUAL(ESP_OK, config_manager_set_value(key, value));

    char small_buffer[5];
    size_t len = sizeof(small_buffer);

    // Act: Try to get the value with a buffer that is too small.
    esp_err_t err = config_manager_get_value(key, small_buffer, &len);

    // Assert: It should fail and tell us the required size.
    TEST_ASSERT_EQUAL(ESP_ERR_NVS_INVALID_LENGTH, err);
    TEST_ASSERT_EQUAL(strlen(value) + 1, len); // len should be updated with required size
}

// --- Test Group for config_manager_set_value ---

static void test_set_value_success_new_and_update(void)
{
    TEST_ASSERT_EQUAL(ESP_OK, config_manager_init());
    const char* key = "my_key";
    
    // 1. Set a new value.
    TEST_ASSERT_EQUAL(ESP_OK, config_manager_set_value(key, "first_value"));
    char buffer[64];
    size_t len = sizeof(buffer);
    TEST_ASSERT_EQUAL(ESP_OK, config_manager_get_value(key, buffer, &len));
    TEST_ASSERT_EQUAL_STRING("first_value", buffer);
    
    // 2. Update the existing value.
    TEST_ASSERT_EQUAL(ESP_OK, config_manager_set_value(key, "second_value"));
    len = sizeof(buffer);
    TEST_ASSERT_EQUAL(ESP_OK, config_manager_get_value(key, buffer, &len));
    TEST_ASSERT_EQUAL_STRING("second_value", buffer);
}

static void test_set_value_key_too_long(void)
{
    // Key "1234567890123456" is 16 chars long, exceeding the 15 char limit.
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, config_manager_set_value("1234567890123456", "some_value"));
}

static void test_set_value_with_empty_string(void)
{
    TEST_ASSERT_EQUAL(ESP_OK, config_manager_init());
    const char* key = "empty_key";
    
    // Act: Set an empty string value.
    TEST_ASSERT_EQUAL(ESP_OK, config_manager_set_value(key, ""));
    
    // Assert: Get it back and confirm it's an empty string.
    char buffer[64];
    size_t len = sizeof(buffer);
    TEST_ASSERT_EQUAL(ESP_OK, config_manager_get_value(key, buffer, &len));
    TEST_ASSERT_EQUAL_STRING("", buffer);
    TEST_ASSERT_EQUAL(1, len); // Should only be the null terminator
}


// The main function that the ESP-IDF test runner will call.
void app_main(void)
{
    UNITY_BEGIN();

    // Run all the test cases.
    RUN_TEST(test_init_on_first_boot_works_as_expected);
    RUN_TEST(test_init_on_subsequent_boot_does_not_overwrite_data);
    RUN_TEST(test_get_value_key_not_found);
    RUN_TEST(test_get_value_key_too_long);
    RUN_TEST(test_get_value_buffer_too_small);
    RUN_TEST(test_set_value_success_new_and_update);
    RUN_TEST(test_set_value_key_too_long);
    RUN_TEST(test_set_value_with_empty_string);
    
    UNITY_END();
}