// #include <stdio.h>
#include "config_manager.h"
// #include "esp_wifi.h"
// #include "esp_event.h"
// #include "esp_netif.h"
#include "esp_log.h"
// #include "nvs_flash.h"

static const char *TAG = "MAIN";


// /**
//  * @brief Event handler for WiFi and IP events
//  * This function handles events related to WiFi connection and IP address assignment.
//  * It attempts to connect to the WiFi network when the station starts, handles disconnections
//  * by retrying the connection, and logs the assigned IP address upon successful connection.
//  */
// static void wifi_event_handler(void* arg, esp_event_base_t event_base,
//                                 int32_t event_id, void* event_data) {
//     // If the station has started, we initiate the connection
//     if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
//         esp_wifi_connect();
//         ESP_LOGI(TAG, "Station started, attempting to connect...");
//     } 
//     // If we disconnect, we cry a little and then try to reconnect
//     else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
//         ESP_LOGI(TAG, "Disconnected from AP, retrying...");
//         esp_wifi_connect();
//     } 
//     // If we finally get an IP address, we celebrate by printing it
//     else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
//         ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
//         ESP_LOGI(TAG, "Connection successful!");
//         ESP_LOGI(TAG, "Got IP Address: " IPSTR, IP2STR(&event->ip_info.ip));
//         ESP_LOGI(TAG, "Gateway: " IPSTR, IP2STR(&event->ip_info.gw));
//     }
// }


// void wifi_init_sta(void) {
//     // Initialize the TCP/IP stack
//     ESP_ERROR_CHECK(esp_netif_init());
//     // Create the default event loop
//     ESP_ERROR_CHECK(esp_event_loop_create_default());
//     esp_netif_create_default_wifi_sta();

//     wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
//     ESP_ERROR_CHECK(esp_wifi_init(&cfg));

//     // Register event handlers for WiFi and IP events
//     esp_event_handler_instance_t instance_any_id;
//     esp_event_handler_instance_t instance_got_ip;
//     ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT,
//                                                         ESP_EVENT_ANY_ID,
//                                                         &wifi_event_handler,
//                                                         NULL,
//                                                         &instance_any_id));
//     ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT,
//                                                         IP_EVENT_STA_GOT_IP,
//                                                         &wifi_event_handler,
//                                                         NULL,
//                                                         &instance_got_ip));
//     // Configure the WiFi connection settings
//     wifi_config_t wifi_config = {
//         .sta = {
//             .ssid = WIFI_SSID,
//             .password = WIFI_PASS,
//             .threshold.authmode = WIFI_AUTH_WPA2_PSK,
//         },
//     };
//     ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA) );
//     ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config) );
//     ESP_ERROR_CHECK(esp_wifi_start() );
//     ESP_LOGI(TAG, "WiFi initialization complete.");
// }

void app_main(void) {
    // esp_err_t ret = nvs_flash_init();
    // if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    //     ESP_ERROR_CHECK(nvs_flash_erase());
    //     ret = nvs_flash_init();
    // }
    // ESP_ERROR_CHECK(ret);
    // ESP_LOGI(TAG, "==================================================");
    // ESP_LOGI(TAG, "Press ENTER in the serial monitor to start WiFi...");
    // ESP_LOGI(TAG, "==================================================");
    // while(getchar() != '\n');

    // ESP_LOGI(TAG, "ESP_WIFI_MODE_STA");    
    // ESP_LOGI(TAG, "Proceeding with WiFi initialization...");

    // wifi_init_sta();
    config_manager_init();
    config_manager_set_value("my_key", "my_value");
    char buffer[64];
    size_t len = sizeof(buffer);
    config_manager_get_value("my_key", buffer, &len);
    ESP_LOGI(TAG, "Retrieved value for 'my_key': %s", buffer);
}