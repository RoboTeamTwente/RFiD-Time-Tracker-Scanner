#include "config_manager.h"
#include "esp_log.h"
#include "networking.h"
#include <stdio.h>
// #include "esp_http_client.h"



#define WIFI_SSID      "RoboTeam Twente"
#define WIFI_PASSWORD  "Oranjebal1"

static const char *TAG = "MAIN";

void app_main(void) {
    ESP_LOGI(TAG, "Starting application...");
    config_manager_init();
    // const char* ssid = malloc(32);
    // const char* password = malloc(64);
    // config_manager_get_wifi_credentials(ssid, 32, password, 64);
    ESP_LOGI(TAG, "SSID: %s", WIFI_SSID);
    ESP_LOGI(TAG, "Password: %s", WIFI_PASSWORD);
    networking_init(WIFI_SSID, WIFI_PASSWORD);
    // free(ssid);
    // free(password);
 // Wait for user to press ENTER
    // URL for your GET request
    const char* get_url = "https://jsonplaceholder.typicode.com/todos/1";
    http_response_t response;
    char* data = malloc(1); // Allocate a dummy non-NULL pointer
    // Call your function with NULL for the data parameter
    esp_err_t err = networking_send_http_request(get_url, data, HTTP_METHOD_GET, &response);
    free(data); // Free the dummy pointer
    if (err == ESP_OK) {
        ESP_LOGI(TAG, "GET request successful. Status code: %d", response.status_code);
        ESP_LOGI(TAG, "Response body: %s", response.body);
        free(response.body); // Free the dynamically allocated response body
    } else {
        ESP_LOGE(TAG, "GET request failed with error: %s", esp_err_to_name(err));
    }
}