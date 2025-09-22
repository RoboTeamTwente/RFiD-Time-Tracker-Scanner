#include "http_server.h"
#include "esp_log.h"
#include "nvs_flash.h"

#include "esp_netif.h"
#include "esp_event.h"
#include "esp_wifi.h"
const static char* TAG = "HTTP_SERVER";

#define ESP_WIFI_SSID "esp_tutorial"
#define ESP_WIFI_PASS "test_esp"
#define ESP_WIFI_CHANNEL 1
#define MAX_STA_CONN 2

void wifi_event_handler(void* arg, esp_event_base_t event_base,
                                  int32_t event_id, void* event_data){
    printf("Event nr: %ld!\n", event_id);
}


esp_err_t init_wifi_ap(){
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
                                                        &wifi_event_handler,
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

esp_err_t init_http_server(){
    init_wifi_ap();
    httpd_handle_t server = NULL;
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    esp_err_t err = httpd_start(&server, &config);
    if(err != ESP_OK){
        ESP_LOGE(TAG, "Cannot start the HTTP server %s", esp_err_to_name(err));
        return err;
    }

    init_API(&server);
    return ESP_OK;
}

static esp_err_t config_get_handler(httpd_req_t *req)
{
    const char* resp_str = "<h1>Hello World</h1>";
    httpd_resp_send(req, resp_str, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;

}

static esp_err_t config_post_handler(httpd_req_t *req)
{
    const char* resp_str = "<h1>Hello World</h1>";
    httpd_resp_send(req, resp_str, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;

}




esp_err_t init_API(httpd_handle_t* server){

    httpd_uri_t config_post_uri= {
    .uri       = "/",
    .method    = HTTP_POST,
    .handler   = config_post_handler,
    .user_ctx  = NULL
    };

    httpd_uri_t config_get_uri= {
    .uri       = "/",
    .method    = HTTP_GET,
    .handler   = config_get_handler,
    .user_ctx  = NULL
    };

    esp_err_t err = httpd_register_uri_handler(*server, &config_get_uri);
    if(err != ESP_OK){
        ESP_LOGE(TAG,"Could not initialize '/' endpoint: %s", esp_err_to_name(err));
        return err;
    }
 

    return ESP_OK;
}