
#include "networking.h" // For the http_response_t type
#include "esp_err.h"
#include "cJSON.h"
#include "esp_log.h"
#include "JSONParser.h"

const char *TAG = "JSONParser";

esp_err_t JSONParser_parse_server_response(const http_response_t* http_response, parsed_server_response_t* parsed_out) {
    // Argument validation
    if (http_response == NULL || parsed_out == NULL) {
        ESP_LOGE(TAG, "Invalid arguments to JSONParser_parse_server_response");
        return ESP_ERR_INVALID_ARG;
    }
    // Parse the JSON body
    cJSON *root = cJSON_Parse(http_response->body);
    if (root == NULL) {
        // Log the specific error from cJSON
        const char *error_ptr = cJSON_GetErrorPtr();
        if (error_ptr != NULL) {
            ESP_LOGE(TAG, "JSON parse error before: %s", error_ptr);
        }
        ESP_LOGE(TAG, "Failed to parse JSON");
        return ESP_ERR_INVALID_STATE;
    }
    // Extract fields from JSON
    esp_err_t err;
    // All these use helper functions to reduce code duplication and improve error handling
    // NOTE: These functions allocate memory for strings, which must be freed by the caller
    // The caller is responsible for freeing the allocated memory even in error cases
    err = JSONParser_copy_string(root, "owner_name", (char**)&parsed_out->name);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to copy 'owner_name' field");
        cJSON_Delete(root);
        free((char*)parsed_out->name);
        return err;
    }
    err = JSONParser_parse_response_state(root, "state", (state_t*)&parsed_out->state);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to parse 'state' field");
        cJSON_Delete(root);
        free((char*)parsed_out->name);
        return err;
    }
    err = JSONParser_copy_int(root, "hours_week", (int*)&parsed_out->hours_week);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to copy 'hours_week' field");
        cJSON_Delete(root);
        free((char*)parsed_out->name);
        return err;
    }
    err = JSONParser_copy_int(root, "hours_day", (int*)&parsed_out->hours_today);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to copy 'hours_day' field");
        cJSON_Delete(root);
        free((char*)parsed_out->name);
        return err;
    }
    cJSON_Delete(root);
    return ESP_OK;
}



esp_err_t JSONParser_parse_response_state(cJSON* root, char* item, state_t *state) {
    if (root == NULL || item == NULL || state == NULL) {
        ESP_LOGE(TAG, "Invalid arguments to JSONParser_parse_response_state");
        return ESP_ERR_INVALID_ARG;
    }
    cJSON *json_item = cJSON_GetObjectItemCaseSensitive(root, item);
    if (!cJSON_IsString(json_item) || (json_item->valuestring == NULL)) {
        ESP_LOGE(TAG, "Invalid or missing 'state' field in JSON");
        return ESP_ERR_INVALID_STATE;
    }
    if (strcmp(json_item->valuestring, "checkin") == 0) {
        *state = STATE_CHECKED_IN;
    } else if (strcmp(json_item->valuestring, "checkout") == 0) {
        *state = STATE_CHECKED_OUT;
    } else if (strcmp(json_item->valuestring, "register") == 0) {
        *state = STATE_REGISTER;
    } else {
        ESP_LOGE(TAG, "Unknown state value: %s", json_item->valuestring);
        return ESP_ERR_INVALID_STATE;
    }
    return ESP_OK;
}


esp_err_t JSONParser_parse_credentials(const char* http_response_body, parsed_credentials_t* parsed_out) {
    // Argument validation
    if (http_response_body == NULL || parsed_out == NULL) {
        ESP_LOGE(TAG, "Invalid arguments to JSONParser_parse_server_response");
        return ESP_ERR_INVALID_ARG;
    }
    // Parse the JSON body
    cJSON *root = cJSON_Parse(http_response_body);
    if (root == NULL) {
        // Log the specific error from cJSON
        const char *error_ptr = cJSON_GetErrorPtr();
        if (error_ptr != NULL) {
            ESP_LOGE(TAG, "JSON parse error before: %s", error_ptr);
        }
        ESP_LOGE(TAG, "Failed to parse JSON");
        return ESP_ERR_INVALID_STATE;
    }
    // Extract fields from JSON
    esp_err_t err;

    err = JSONParser_copy_string(root, "scanner_id", (char**)&parsed_out->scanner_id);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to copy 'scanner_id' field");
        cJSON_Delete(root);
        free((char*)parsed_out->scanner_id);
        return err;
    }
    err = JSONParser_copy_string(root, "ssid", (char**)&parsed_out->ssid);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to copy 'ssid' field");
        cJSON_Delete(root);
        free((char*)parsed_out->scanner_id);
        free((char*)parsed_out->ssid);
        return err;
    }
    err = JSONParser_copy_string(root, "password", (char**)&parsed_out->password);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to copy 'password' field");
        cJSON_Delete(root);
        free((char*)parsed_out->scanner_id);
        free((char*)parsed_out->ssid);
        free((char*)parsed_out->password);
        return err;
    }
    err = JSONParser_copy_string(root, "server_url", (char**)&parsed_out->server_url);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to copy 'server_url' field");
        cJSON_Delete(root);
        free((char*)parsed_out->scanner_id);
        free((char*)parsed_out->ssid);
        free((char*)parsed_out->password);
        free((char*)parsed_out->server_url);
        return err;
    }
    cJSON_Delete(root);
    return ESP_OK;
}

esp_err_t JSONParser_copy_string(cJSON* root, char* item, char** dest) {
    if (root == NULL || item == NULL || dest == NULL) {
        ESP_LOGE(TAG, "Invalid arguments to JSONParser_copy_string");
        return ESP_ERR_INVALID_ARG;
    }
    cJSON *json_item = cJSON_GetObjectItemCaseSensitive(root, item);
    if (!cJSON_IsString(json_item) || (json_item->valuestring == NULL)) {
        ESP_LOGE(TAG, "Invalid or missing string field in JSON");
        return ESP_ERR_INVALID_STATE;
    }
    *dest = malloc(strlen(json_item->valuestring) + 1);
    if (*dest == NULL) {
        ESP_LOGE(TAG, "Memory allocation failed for string field");
        return ESP_ERR_NO_MEM;
    }
    strncpy(*dest, json_item->valuestring, strlen(json_item->valuestring) + 1);
    return ESP_OK;
}



esp_err_t JSONParser_copy_int(cJSON* root, char* item, int* dest) {
    if (root == NULL || item == NULL || dest == NULL) {
        ESP_LOGE(TAG, "Invalid arguments to JSONParser_copy_int");
        return ESP_ERR_INVALID_ARG;
    }
    cJSON *json_item = cJSON_GetObjectItemCaseSensitive(root, item);
    if (!cJSON_IsNumber(json_item)) {
        ESP_LOGE(TAG, "Invalid or missing integer field in JSON");
        return ESP_ERR_INVALID_STATE;
    }
    *dest = json_item->valueint;
    return ESP_OK;
}