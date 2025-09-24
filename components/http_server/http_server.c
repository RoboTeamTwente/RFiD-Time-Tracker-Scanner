#include "http_server.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "networking.h"

#include "esp_netif.h"
#include "esp_event.h"
#include "esp_wifi.h"
#include "config_form.h"  // generated automatically

const static char* TAG = "HTTP_SERVER";



esp_err_t init_http_server(http_server_endpoint_config_t* config){
    httpd_handle_t server = NULL;
    httpd_config_t httpd_config = HTTPD_DEFAULT_CONFIG();
    esp_err_t err = httpd_start(&server, &httpd_config);
    if(err != ESP_OK){
        ESP_LOGE(TAG, "Cannot start the HTTP server %s", esp_err_to_name(err));
        return err;
    }

    init_API(&server, config);

    return ESP_OK;
}



static esp_err_t config_get_handler(httpd_req_t *req)
{
    ESP_LOGI(TAG, "Serving configuration form");
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, (const char*)config_form, config_form_len);    
    return ESP_OK;

}

static esp_err_t config_post_handler(httpd_req_t *req)
{
    http_request_callback* process_crendentials = *(http_request_callback*) req->user_ctx;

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
    esp_err_t err = process_crendentials(content);
    if (err != ESP_OK) {
        char* error_message = malloc(64);
        snprintf(error_message, 64, "Failed to process credentials: %s", esp_err_to_name(err));
        ESP_LOGE(TAG, "%s", error_message);
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, error_message);
        free(error_message);
        return ESP_FAIL;
    }
    // Send response
    const char *resp_str = "Data received successfully";
    httpd_resp_send(req, resp_str, HTTPD_RESP_USE_STRLEN);

    return ESP_OK;
}


esp_err_t init_API(httpd_handle_t* server, http_server_endpoint_config_t* config){
    if (server == NULL || config == NULL) {
        ESP_LOGE(TAG, "Invalid arguments to init_API");
        return ESP_ERR_INVALID_ARG;
    }
    if (config->config_endpoint != NULL) {
        ESP_LOGI(TAG, "Setting up config endpoint");
        httpd_uri_t config_post_uri= {
        .uri       = "/",
        .method    = HTTP_POST,
        .handler   = config_post_handler,
        .user_ctx  = config->config_endpoint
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
    } else {
        ESP_LOGI(TAG, "Config endpoint is disabled");
    }
    return ESP_OK;
}

    
 
 
