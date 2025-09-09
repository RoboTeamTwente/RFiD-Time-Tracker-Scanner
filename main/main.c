#include "config_manager.h"
#include "esp_log.h"
#include "networking.h"
#include <stdio.h>
#include "JSONParser.h"
#include "config_manager.h"
// #include "esp_http_client.h"

static const char *TAG = "MAIN";

char ssid[32];
char password[64];

// function signatures
void superloop(void);
esp_err_t init(void);


/**
 * @brief Initializes the configuration manager and networking.
 *       Retrieves WiFi credentials from non-volatile storage and initializes the networking stack.
 */
esp_err_t init(void) {
    esp_err_t ret;
    ret = config_manager_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize config manager: %s", esp_err_to_name(ret));
        return ret;
    }
    ret = config_manager_get_wifi_credentials(ssid, sizeof(ssid), password, sizeof(password));
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to get WiFi credentials: %s", esp_err_to_name(ret));
        return ret;

    }
    ret = networking_init(ssid, password);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize networking: %s", esp_err_to_name(ret));
        return ret;
    }
    return ESP_OK;
}

void superloop(void) {
    while (1) {
        // Main application logic would go here
        // Flow:
        // 1. Wait for RFID scan
        // 2. Send HTTP request with scanned ID
        // 4. Check response status code
        // 5. If 200:
        //    a. Parse JSON response
        //    b. Update display with user info and status
        // 6. If not 200:
        //    a. Show error message on display
        // 7. Wait for a short period before next scan
        vTaskDelay(pdMS_TO_TICKS(1000)); // Placeholder delay
    }
}

void app_main(void) {
    esp_err_t ret;
    ret = init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Initialization failed: %s", esp_err_to_name(ret));
        // TODO: Display error on screen and halt
        return;
    }
    ESP_LOGI(TAG, "Initialization successful, proceeding with main application logic");
    superloop();
}



