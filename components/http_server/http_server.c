#include "http_server.h"
#include "esp_log.h"
#include "nvs_flash.h"

#include "esp_netif.h"
#include "esp_event.h"
#include "esp_wifi.h"
#include "config_form.h"  // generated automatically
const static char* TAG = "HTTP_SERVER";

#define ESP_WIFI_SSID "esp_tutorial"
#define ESP_WIFI_PASS "test_esp"
#define ESP_WIFI_CHANNEL 1
#define MAX_STA_CONN 1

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

esp_err_t init_http_server(credentials_callback* callback){
    init_wifi_ap();
    httpd_handle_t server = NULL;
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    esp_err_t err = httpd_start(&server, &config);
    if(err != ESP_OK){
        ESP_LOGE(TAG, "Cannot start the HTTP server %s", esp_err_to_name(err));
        return err;
    }

    init_API(&server, callback);
    return ESP_OK;
}



static esp_err_t config_get_handler(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, (const char*)config_form, config_form_len);    
    return ESP_OK;

}

static esp_err_t config_post_handler(httpd_req_t *req)
{
    credentials_callback* process_crendentials = *(credentials_callback*) req->user_ctx;

    int total_len = req->content_len+1; //for the null terminate

    char content[total_len];

    int received = 0;
    while (received < req->content_len) {

        int ret = httpd_req_recv(req, content + received, total_len - received);
        if(total_len == 0){
            ESP_LOGW(TAG, "Received buffer lenght is 0");
        }
        if (ret < 0) { // Timeout or error
            if (ret == HTTPD_SOCK_ERR_TIMEOUT) {
                ESP_LOGW(TAG, "timed out");
                continue; // retry
            }
            httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Failed to receive data:"); //send in this way, because it closes the socket now 
            ESP_LOGE(TAG, "Failed to get the data: %i", ret);
            return ESP_FAIL;
        }
        received += ret;
    }
    content[received] = '\0';  // Null-terminate the data

    ESP_LOGI(TAG, "Received POST data: %s", content);
    ESP_ERROR_CHECK(process_crendentials(content));
    // Send response
    const char *resp_str = "Data received successfully";
    httpd_resp_send(req, resp_str, HTTPD_RESP_USE_STRLEN);

    return ESP_OK;
}





esp_err_t init_API(httpd_handle_t* server, credentials_callback* callback){

    httpd_uri_t config_post_uri= {
    .uri       = "/",
    .method    = HTTP_POST,
    .handler   = config_post_handler,
    .user_ctx  = callback
    };

    httpd_uri_t config_get_uri= {
    .uri       = "/",
    .method    = HTTP_GET,
    .handler   = config_get_handler,
    .user_ctx  = NULL
    };



    esp_err_t err = httpd_register_uri_handler(*server, &config_get_uri);
    if(err != ESP_OK){
        ESP_LOGE(TAG,"Could not initialize '/' get endpoint: %s", esp_err_to_name(err));
        return err;
    }

    err = httpd_register_uri_handler(*server, &config_post_uri);
    if(err != ESP_OK){
        ESP_LOGE(TAG,"Could not initialize '/' post endpoint: %s", esp_err_to_name(err));
        return err;
    }
 
 

    return ESP_OK;
}