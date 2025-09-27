#include "networking.h"


#include <string.h>
#include <stdlib.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "esp_netif.h"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"


#define ESP_WIFI_SSID "RTT Scanner Setup"
#define ESP_WIFI_PASS "rttsetup"
#define ESP_WIFI_CHANNEL 1
#define MAX_STA_CONN 1



#define MAX_HTTP_OUTPUT_BUFFER 256


static const char *TAG = "NETWORKING";


// WiFi configuration
#define WIFI_MAXIMUM_RETRY  5

static EventGroupHandle_t s_wifi_event_group;

#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1

static int s_retry_num = 0;

void ap_event_handler(void* arg, esp_event_base_t event_base,
                                  int32_t event_id, void* event_data){
    ESP_LOGI(TAG, "Event nr: %ld!\n", event_id);
}


static void event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data) {
    // handle station start event
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
        ESP_LOGI(TAG, "WiFi started, attempting to connect...");
    }
    // handle station disconnected event
    else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        if (s_retry_num < WIFI_MAXIMUM_RETRY) {
            esp_wifi_connect();
            s_retry_num++;
            ESP_LOGW(TAG, "Retrying to connect to the AP");
        } else {
            ESP_LOGE(TAG, "Failed to connect to the AP after %d attempts", WIFI_MAXIMUM_RETRY);
            xEventGroupSetBits(s_wifi_event_group, WIFI_FAIL_BIT);
        }
        ESP_LOGI(TAG,"Disconnected from WiFi");
    }
    // handle station got IP event
    else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "Got IP Address:" IPSTR, IP2STR(&event->ip_info.ip));
        s_retry_num = 0;
        xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
    }
}

esp_err_t networking_init_ap(){
        // 1. Initialize NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ESP_LOGW(TAG,"Erased NVS");
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // 2. Initialize network stack
    ESP_ERROR_CHECK(esp_netif_init());

    // 3. Create default event loop, to handle wifi events
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    // 4. Create default Wi-Fi AP
    esp_netif_create_default_wifi_ap(); 

    //start with default config
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    //setup wifi event handler
    esp_event_handler_instance_register(WIFI_EVENT,
                                            ESP_EVENT_ANY_ID,
                                            &ap_event_handler,
                                            NULL,
                                            NULL);

    wifi_config_t wifi_config = {
        .ap = {
            .ssid = ESP_WIFI_SSID,
            .ssid_len = strlen(ESP_WIFI_SSID),
            .channel = ESP_WIFI_CHANNEL,
            .password = ESP_WIFI_PASS,
            .max_connection = MAX_STA_CONN,
            .authmode = WIFI_AUTH_WPA2_PSK,
            .pmf_cfg = {
                .required = true,
            },
        },
    };

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP)); 

    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &wifi_config));

    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "wifi_init_softap finished. SSID:%s password:%s channel:%d",
            ESP_WIFI_SSID, ESP_WIFI_PASS, ESP_WIFI_CHANNEL);
    return ESP_OK;
}


esp_err_t networking_init_wifi(const char* ssid, const char* password) {
    // Initialize NVS
    ESP_LOGI(TAG, "Initializing default NVS for networking.");
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    ESP_LOGI(TAG, "Initializing network stack.");

    // Initialize wifi event group
    s_wifi_event_group = xEventGroupCreate();
    if (s_wifi_event_group == NULL) {
        ESP_LOGE(TAG, "Failed to create event group");
        return ESP_FAIL;
    }

    // Initialize the TCP/IP stack
    ESP_ERROR_CHECK(esp_netif_init());
    // Create the default event loop
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    // Initialize configure WiFi
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    // Register event handlers for WiFi and IP events
    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_t instance_got_ip;
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT,
                                                        ESP_EVENT_ANY_ID,
                                                        &event_handler,
                                                        NULL,
                                                        &instance_any_id));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT,
                                                        IP_EVENT_STA_GOT_IP,
                                                        &event_handler,
                                                        NULL,
                                                        &instance_got_ip));
    // Configure the WiFi connection settings
    wifi_config_t wifi_config = {
        .sta = {
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
            .pmf_cfg = {
                .capable = true,
                .required = false
            },
        },
    };
    strncpy((char*)wifi_config.sta.ssid, ssid, sizeof(wifi_config.sta.ssid) - 1);
    strncpy((char*)wifi_config.sta.password, password, sizeof(wifi_config.sta.password) - 1);

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA) );
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config) );
    ESP_ERROR_CHECK(esp_wifi_start() );
    EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group,
            WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
            pdFALSE, // Don't clear the bits on exit
            pdFALSE, // Wait for either bit
            portMAX_DELAY); // Wait forever. Or until the watchdog gets us.

    if (bits & WIFI_CONNECTED_BIT) {
        ESP_LOGI(TAG, "Successfully connected to SSID: %s", ssid);
        return ESP_OK;
    } else if (bits & WIFI_FAIL_BIT) {
        ESP_LOGE(TAG, "Failed to connect to SSID: %s after max retries.", ssid);
        return ESP_FAIL;
    } else {
        ESP_LOGE(TAG, "An unknown error occurred while connecting.");
        return ESP_FAIL;
    }
}


esp_err_t networking_send_http_request(const char* url, const char* data, esp_http_client_method_t http_request_type, http_response_t* response) {
    ESP_LOGI(TAG, "Sending request to %s", url);
    ESP_LOGI(TAG, "Request data: %s", data);
    if (url == NULL || data == NULL || response == NULL) {
        ESP_LOGE(TAG, "Invalid arguments to networking_send_http_request");
        return ESP_ERR_INVALID_ARG;
    }

    esp_http_client_config_t config = {
        .url = url,
        .timeout_ms = 10000,
        .crt_bundle_attach = esp_crt_bundle_attach,
        .user_agent = "esp-idf/1.0 esp32",
        // .user_data = local_response_buffer,
        .disable_auto_redirect = true,
    };

    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (client == NULL) {
        ESP_LOGE(TAG, "Failed to initialize HTTP client");
        return ESP_FAIL;
    }
    esp_err_t err = esp_http_client_set_header(client, "Content-Type", "application/json");
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set HTTP header: %s", esp_err_to_name(err));
        esp_http_client_cleanup(client);
        return err;
    }

    err = esp_http_client_set_method(client, http_request_type);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set HTTP method: %s", esp_err_to_name(err));
        esp_http_client_cleanup(client);
        return err;
    }
    if (http_request_type == HTTP_METHOD_POST || http_request_type == HTTP_METHOD_PUT) {
        if (data != NULL) {
            esp_http_client_set_header(client, "Content-Type", "application/json");
            esp_http_client_set_post_field(client, data, strlen(data));
        } else {
            ESP_LOGW(TAG, "POST/PUT request made with NULL data.");
        }
    }
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set HTTP post field: %s", esp_err_to_name(err));
        esp_http_client_cleanup(client);
        return err;
    }
    if (url == NULL || response == NULL) {
        ESP_LOGE(TAG, "Invalid URL or response pointer");
        return ESP_ERR_INVALID_ARG;
    }
    response->body = NULL;
    response->status_code = 0;
    
    // esp_http_client_perform doesn't work for this
    // Manually perform the steps to have more control and better error handling
    err = esp_http_client_open(client, strlen(data));
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to open HTTP connection: %s", esp_err_to_name(err));
        esp_http_client_cleanup(client);
        return err;
    }
    esp_http_client_write(client, data, strlen(data));

    response->content_length = esp_http_client_fetch_headers(client);
    response->status_code = esp_http_client_get_status_code(client);

    ESP_LOGI(TAG, "HTTP Status = %d, content_length = %d", response->status_code, response->content_length);
    if (response->content_length <= 0) {
        ESP_LOGW(TAG, "No content received in response");
        response->content_length = 0;
        response->body = (char*) calloc(1, sizeof(char));
    }
    else {
        response->body = (char*) malloc(response->content_length + 1);
        if (response->body == NULL) {
            ESP_LOGE(TAG, "Failed to allocate memory for response body");
            err = ESP_ERR_NO_MEM;
        } else {
            int read_len = esp_http_client_read_response(client, response->body, response->content_length);
            if (read_len > 0) {
                response->body[read_len] = '\0'; // Null-terminate
                ESP_LOGI(TAG, "Response body: %s", response->body);
            } else {
                ESP_LOGE(TAG, "Failed to read response data (read_len: %d)", read_len);
                free(response->body); // Clean up on failed read
                response->body = NULL;
                err = ESP_FAIL;
            }
        }
    }
    // Close connection and cleanup
    esp_http_client_close(client);
    esp_http_client_cleanup(client);

    return err;


}