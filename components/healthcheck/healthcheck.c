#include "esp_err.h"
#include "networking.h"
#include "healthcheck.h"
#include "esp_log.h"

static const char* TAG = "HEALTH_CHECKER";
static const char* json_body_template = "{\"device_id\":\"%s\"}";
static const char* json_body;
/**
 * @brief Performs a single health check by sending an HTTP POST request to the specified URL.
 * @param[in] url The target URL for the health check.
 * @param[in] scanner_id The unique identifier for the scanner device, included in the request body.
 */
esp_err_t healthcheck_perform(const char* url, const char* scanner_id) {
    http_response_t response = {0};

    char json_body[256];
    snprintf(json_body, sizeof(json_body), json_body_template, scanner_id);

    esp_err_t ret = networking_send_http_request(url, json_body, HTTP_METHOD_POST, &response);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Health check HTTP request failed: %s", esp_err_to_name(ret));
        return ret;
    }
    ESP_LOGI(TAG, "Health check HTTP Response: %d", response.status_code);
    if (response.status_code != 200) {
        ESP_LOGW(TAG, "Health check failed with status code: %d", response.status_code);
        free(response.body);
        return ESP_FAIL;
    }
    free(response.body);
    return ESP_OK;
}



/**
 * @brief The main task function that performs periodic health checks.
 * This function runs indefinitely, sleeping for the configured interval between checks.
 * @param[in] arg Void pointer to a healthcheck_config_t structure containing the configuration parameters.
 */
static void healthcheck_task(void* arg) {
    // Cast the argument back to healthcheck_config_t pointer
    healthcheck_config_t* config = (healthcheck_config_t*)arg;
    if (config == NULL) {
        ESP_LOGE(TAG, "Healthcheck task received NULL config");
        vTaskDelete(NULL);
        return;
    }
    while (true) {
        esp_err_t err = healthcheck_perform(config->target_url, config->scanner_id);
        // Update health status based on the result
        *(config->healthy) = (err == ESP_OK);
        vTaskDelay(pdMS_TO_TICKS(config->interval_ms));
    }
    // Should never reach here
    free(config);
    vTaskDelete(NULL);
}
esp_err_t healthcheck_init(healthcheck_config_t* config) {
    if (config == NULL || config->target_url == NULL || config->interval_sec == 0 || config->healthy == NULL) {
        ESP_LOGE(TAG, "Invalid healthcheck configuration");
        return ESP_ERR_INVALID_ARG;
    }
    // Heap allocate the config to ensure it is available in the health check task
    healthcheck_config_t* cfg = malloc(sizeof(healthcheck_config_t));
    if (cfg == NULL) {
        ESP_LOGE(TAG, "Failed to allocate memory for healthcheck config");
        return ESP_ERR_NO_MEM;
    }
    // Copy the provided config into the allocated memory
    memcpy(cfg, config, sizeof(healthcheck_config_t));

    // Generate json body
    json_body = malloc(256);
    if (json_body == NULL) {
        ESP_LOGE(TAG, "Failed to allocate memory for json body");
        free(cfg);
        return ESP_ERR_NO_MEM;
    }
    snprintf((char*)json_body, 256, json_body_template, cfg->scanner_id);
    xTaskCreate(
        healthcheck_task,
        "healthcheck_task",
        4096,
        (void*)cfg,
        tskIDLE_PRIORITY + 1,
        5,
        NULL,
    );
    return ESP_OK;
}
