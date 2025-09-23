#include "config_manager.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_log.h"
#include "esp_mac.h"
#include <string.h>
#include <stdio.h>

// A tag for our log messages
static const char *TAG = "CONFIG_MANAGER";
#define WIFI_SSID      "RoboTeam Twente"
#define WIFI_PASSWORD  "Oranjebal1"
#define SERVER_URL     "http://rtt.roboteamtwente.nl"

// The "namespace" under which all our config values will be stored in NVS.
#define NVS_NAMESPACE "app_config"

/**
 * @brief (Private) Sets the default key-value pairs in NVS.
 * This is a sacred duty performed only on the first boot.
 *
 * @param nvs_handle A handle to the opened NVS namespace.
 * @return esp_err_t ESP_OK on success.
 */
static esp_err_t set_default_fields(nvs_handle_t nvs_handle)
{
    ESP_LOGI(TAG, "Setting default configuration values from .env file.");

    // Note: We are calling the low-level nvs_set_str directly here.
    esp_err_t err;

    err = nvs_set_str(nvs_handle, "wifi_ssid", WIFI_SSID);
    if (err != ESP_OK) return err;

    err = nvs_set_str(nvs_handle, "wifi_password", WIFI_PASSWORD);
    if (err != ESP_OK) return err;

    err = nvs_set_str(nvs_handle, "server_url", SERVER_URL);
    if (err != ESP_OK) return err;

    return ESP_OK;
}


esp_err_t config_manager_init(int* is_setup)
{
    // 1. Initialize the NVS flash partition. This is a prerequisite.
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        // NVS partition was truncated and needs to be erased
        // Retry nvs_flash_init
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);

    // 2. Open the NVS namespace. All keys will be stored under this name.
    nvs_handle_t nvs_handle;
    err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &nvs_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Error opening NVS handle: %s", esp_err_to_name(err));
        return err;
    }

    // 3. Check for our "setup_complete" flag.
    size_t required_size = 0; 
    err = nvs_get_str(nvs_handle, "wifi_ssid",NULL, &required_size);
    esp_err_t err1 = nvs_get_str(nvs_handle, "wifi_password",NULL, &required_size);
    esp_err_t err2 = nvs_get_str(nvs_handle, "server_url",NULL, &required_size);

    if (err == ESP_ERR_NVS_NOT_FOUND || err1 == ESP_ERR_NVS_NOT_FOUND || err2 == ESP_ERR_NVS_NOT_FOUND) {
        // This is the "first boot" scenario. The key doesn't exist.
        ESP_LOGW(TAG, " Not all config values found. Assuming first boot, running setup.");
        *is_setup = 1;
        // Erase the entire namespace to ensure a clean slate before writing defaults.
        err = nvs_erase_all(nvs_handle);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Failed to erase NVS namespace: %s", esp_err_to_name(err));
            nvs_close(nvs_handle);
            return err;
        }
        ESP_LOGI(TAG, "NVS namespace '%s' wiped clean.", NVS_NAMESPACE);

        // Call our private function to set the default values
        // err = set_default_fields(nvs_handle);
        // if (err != ESP_OK) {
        //     ESP_LOGE(TAG, "Failed to set default fields: %s", esp_err_to_name(err));
        //     nvs_close(nvs_handle);
        //     return err;
        // }

        // Now, set the flag to 1 (true) so this block never runs again.
        err = nvs_set_u8(nvs_handle, "setup_complete", 1);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Failed to set 'setup_complete' flag: %s", esp_err_to_name(err));
            nvs_close(nvs_handle);
            return err;
        }

        // 4. Commit all the changes to flash.
        err = nvs_commit(nvs_handle);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Failed to commit changes to NVS: %s", esp_err_to_name(err));
        } else {
            ESP_LOGI(TAG, "Default configuration saved and committed to NVS.");
        }

    } else if (err == ESP_OK) {
        // The flag was found, so we can assume the device is configured.
        ESP_LOGI(TAG, "'setup_complete' flag found. Skipping default setup.");
    } else {
        // Some other error occurred.
        ESP_LOGE(TAG, "Error reading 'setup_complete' flag: %s", esp_err_to_name(err));
    }

    // 5. Close the NVS handle to free up resources.
    nvs_close(nvs_handle);
    return err;
}


esp_err_t config_manager_set_value(const char* key, const char* value)
{
    if (strlen(key) > 15) {
        ESP_LOGE(TAG, "NVS key '%s' exceeds maximum length of 15 characters.", key);
        return ESP_ERR_INVALID_ARG;
    }
    nvs_handle_t nvs_handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &nvs_handle);
    if (err != ESP_OK) return err;

    err = nvs_set_str(nvs_handle, key, value);
    if (err == ESP_OK) {
        err = nvs_commit(nvs_handle);
    }

    nvs_close(nvs_handle);
    return err;
}


esp_err_t config_manager_get_value(const char* key, char* buffer, size_t* length)
{
    if (strlen(key) > 15) {
        ESP_LOGE(TAG, "NVS key '%s' exceeds maximum length of 15 characters.", key);
        return ESP_ERR_INVALID_ARG;
    }

    nvs_handle_t nvs_handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READONLY, &nvs_handle);
    if (err != ESP_OK) return err;

    err = nvs_get_str(nvs_handle, key, buffer, length);

    nvs_close(nvs_handle);
    return err;
}


esp_err_t config_manager_get_wifi_credentials(char* ssid_buffer, size_t ssid_buffer_size, char* password_buffer, size_t password_buffer_size) {
    esp_err_t err;

    size_t ssid_len = ssid_buffer_size; 
    err = config_manager_get_value("wifi_ssid", ssid_buffer, &ssid_len);

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to get 'wifi_ssid' from config manager. Error: %s", esp_err_to_name(err));
        // You might get ESP_ERR_NVS_NOT_FOUND if the key doesn't exist,
        // or ESP_ERR_NVS_INVALID_LENGTH if your buffer is too small.
        return err;
    }

    size_t password_len = password_buffer_size;
    err = config_manager_get_value("wifi_password", password_buffer, &password_len);

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to get 'wifi_password' from config manager. Error: %s", esp_err_to_name(err));
        // Clear the SSID buffer on failure: since we couldn't get the password, we need to forget the SSID too.
        memset(ssid_buffer, 0, ssid_buffer_size);
        return err;
    }
    ESP_LOGI(TAG, "Successfully retrieved WiFi credentials from NVS.");

    return ESP_OK;
}
