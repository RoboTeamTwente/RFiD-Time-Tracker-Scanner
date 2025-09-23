#include "cJSON.h"
#include "config_manager.h"
#include "esp_err.h"
#include "esp_log.h"
#include "networking.h"
#include <stdio.h>
#include "JSONParser.h"
#include "scanner.h"
#include "config_manager.h"
#include "ui_manager.h"
#include "http_server.h"
// #include "esp_http_client.h"

static const char *TAG = "MAIN";

#define api_body_template "{\"card_id\":\"%s\",\"device_id\":\"%s\"}"


char device_id[32] = "RFID-Scanner-001"; // Unique identifier for this scanner device
char server_url[128] = "https://rfid-tracker.roboteamtwente.nl/register_scan/"; // Server endpoint for HTTP requests
char ssid[32];
char password[64];

// function signatures
void superloop(void);
esp_err_t init(void);

void show_idle_state(void) {
    ui_manager_clear_display();
    ui_manager_set_led_color(LED_COLOR_WHITE);
    ui_manager_display_message(NULL, "READY", "Please scan your card", NULL);
    ESP_LOGI(TAG, "System is idle and ready for scans");
}

void handle_error_state(const char* message) {
    ESP_LOGE(TAG, "%s", message);
    ui_manager_display_message(NULL, "ERROR", message, NULL);
    ui_manager_set_led_color(LED_COLOR_RED);
    ui_manager_play_sound(UI_SOUND_ERROR);
    vTaskDelay(pdMS_TO_TICKS(5000));
    show_idle_state();
    return;
}

void on_card_scanned(uint8_t* uid, uint8_t length) {
    ESP_LOGI(TAG, "Scanner event received: uid=%.*s", length, uid);
    if (uid == NULL) {
        ESP_LOGE(TAG, "Received NULL UID in scanner event");
        return;
    }
    // Send HTTP request with scanned ID
    char* uid_str = (char*) malloc(2 * length + 1);
    for (size_t i = 0; i < length; i++) {
        sprintf(&uid_str[i * 2], "%02X", uid[i]); 
    }
    
    ESP_LOGI(TAG, "Scanned UID: %s", uid_str);
    ui_manager_display_message(NULL, "SCANNED ID:", uid_str, "Processing...");
    ui_manager_set_led_color(LED_COLOR_BLUE);
    ui_manager_play_sound(UI_SOUND_SCANNED_AWAIT);
    char* request_body = (char*)malloc(256);
    snprintf(request_body, 256, api_body_template, uid_str, device_id);
    ESP_LOGI(TAG, "Request Body: %s", request_body);

    http_response_t response = {0};
    esp_err_t ret = networking_send_http_request(server_url, request_body, HTTP_METHOD_POST, &response);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "HTTP request failed: %s", esp_err_to_name(ret));
        handle_error_state("Network error");
        free(request_body);
        return;
    }
    ESP_LOGI(TAG, "HTTP Response: %d, Body: %s", response.status_code, response.body ? response.body : "NULL");
    free(request_body);
    // unauthorized 403
    if (response.status_code == 403) {
        handle_error_state("Not Authorized");
        free(response.body);
        free(uid_str);
        return;
    }
    // Card not registered 404
    if (response.status_code == 404) {
        handle_error_state("Card not Registered");
        free(response.body);
        free(uid_str);
        return;
    }
    // Internal Server Error 500
    if (response.status_code == 500) {
        handle_error_state("Server Error");
        free(response.body);
        free(uid_str);
        return;
    }
    // Success 200
    if (response.status_code != 200) {
        handle_error_state("Unexpected server response");
        free(response.body);
        free(uid_str);
        return;
    }
    // Parse JSON response
    parsed_response_t parsed = {0};
    ret = JSONParser_parse_server_response(&response, &parsed);
    free(response.body);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to parse server response: %s", esp_err_to_name(ret));
        handle_error_state("Invalid server response");
        free(uid_str);
        return;
    }
    ESP_LOGI(TAG, "Parsed Response: Name=%s, State=%d, Hours Today=%d, Hours Week=%d",
             parsed.name ? parsed.name : "NULL",
             parsed.state,
             parsed.hours_today,
             parsed.hours_week);
    
    char* hours_today_str = malloc(24);
    char* hours_week_str = malloc(24);
    snprintf(hours_today_str, 24, "Hours Today: %d", parsed.hours_today);
    snprintf(hours_week_str, 24, "Hours This Week: %d", parsed.hours_week);
    if (parsed.state == STATE_CHECKED_IN) {
        ui_manager_display_message("CHECKED IN:", parsed.name ? parsed.name : "Unknown", hours_today_str, hours_week_str);
        ui_manager_set_led_color(LED_COLOR_GREEN);
        ui_manager_play_sound(UI_SOUND_CHECKIN);
    } else if (parsed.state == STATE_CHECKED_OUT) {
        ui_manager_display_message("CHECKED OUT:", parsed.name ? parsed.name : "Unknown", hours_today_str, hours_week_str);
        ui_manager_set_led_color(LED_COLOR_BLUE);
        ui_manager_play_sound(UI_SOUND_CHECKOUT);
    } else if (parsed.state == STATE_REGISTER) {
        ui_manager_display_message(NULL, "REGISTER USER:", parsed.name ? parsed.name : "Unknown", NULL);
        ui_manager_set_led_color(LED_COLOR_PURPLE);
        ui_manager_play_sound(UI_SOUND_REGISTRATION_SUCCESS);
    } else {
        handle_error_state("Unknown user state");
        free((char*)parsed.name);
        free(uid_str);
    }
    free((char*)parsed.name);
    free(uid_str);
    free(hours_today_str);
    free(hours_week_str);
    vTaskDelay(pdMS_TO_TICKS(5000));
    show_idle_state();
    return;
}


esp_err_t on_credentials_received(char* credentials){
    char* value;
    cJSON* credentials_json = cJSON_Parse(credentials);
   
    esp_err_t err = JSONParser_copy_string(credentials_json,"ssid",&value);
    if(err == ESP_OK){
        err = config_manager_set_value("wifi_ssid",value);
        if(err != ESP_OK){
            ESP_LOGW(TAG, "Could not set ssid in nvs: %s", esp_err_to_name(err));
        }
    }
    else{
        ESP_LOGW(TAG, "Could not get the ssid: %s",esp_err_to_name(err));
    }
    free(value);

    JSONParser_copy_string(credentials_json,"password",&value);
    if(err == ESP_OK){
        err = config_manager_set_value("wifi_password",value);
        if(err != ESP_OK){
            ESP_LOGW(TAG, "Could not set password in nvs: %s", esp_err_to_name(err));
        }
    }
    else{
        ESP_LOGW(TAG, "Could not get the password: %s",esp_err_to_name(err));
    }    free(value);


    JSONParser_copy_string(credentials_json,"server",&value);
    if(err == ESP_OK){
        err = config_manager_set_value("server_url",value);
        if(err != ESP_OK){
            ESP_LOGW(TAG, "Could not set server address in nvs: %s", esp_err_to_name(err));
        }
    }
    else{
        ESP_LOGW(TAG, "Could not get the server address: %s",esp_err_to_name(err));
    }    free(value);

    return ESP_OK;
}
/** 
 * @brief Initializes the http server and sets up the Access Point. 
 */
esp_err_t http_server_init(){
    ESP_LOGI(TAG, "Startin HTTP server");
    return init_http_server( &on_credentials_received);
}

/**
 * @brief Initializes the configuration manager and networking.
 *       Retrieves WiFi credentials from non-volatile storage and initializes the networking stack.
 */
esp_err_t init(void) {
    esp_err_t ret;
    int in_setup = 0;
    ret = ui_manager_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize UI manager: %s", esp_err_to_name(ret));
        return ret;
    }

    ui_manager_display_message(NULL, "SETTING UP...", "Fetching Configuration...", NULL);
    ret = config_manager_init(&in_setup);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize config manager: %s", esp_err_to_name(ret));
        ui_manager_display_message(NULL, "ERROR", "Failed to fetch configuration", NULL);
        return ret;
    }

    if(in_setup == 1){
        ui_manager_display_message(NULL, "SETTIN UP...", "Starting Webserver...",NULL);
        ret = http_server_init();
        if (ret != ESP_OK) {
            ui_manager_display_message(NULL, "ERROR", "Failed to start HTTP server", NULL);
            return ret;
        }
        ui_manager_display_message(NULL, "In setup mode!","Put in credentials in the webserver",NULL);
        return ESP_OK;
    }
    ui_manager_display_message(NULL, "SETTING UP...", "Fetching Network Credentials...", NULL);
    ret = config_manager_get_wifi_credentials(ssid, sizeof(ssid), password, sizeof(password));
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to get WiFi credentials: %s", esp_err_to_name(ret));
        ui_manager_display_message(NULL, "ERROR", "Failed to get WiFi credentials", NULL);
        return ret;

    }
    ui_manager_display_message(NULL, "SETTING UP...", "Connecting to Wifi...", NULL);
    ret = networking_init(ssid, password);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize networking: %s", esp_err_to_name(ret));
        ui_manager_display_message(NULL, "ERROR", "Failed to connect to WiFi", NULL);
        return ret;
    }
    ui_manager_display_message(NULL, "SETTING UP...", "Connecting to scanner...", NULL);
    ret = input_handler_init(on_card_scanned);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize scanner: %s", esp_err_to_name(ret));
        ui_manager_display_message(NULL, "ERROR", "Failed to connect to scanner", NULL);
        return ret;
    }
    ESP_LOGI(TAG, "Initialization complete");
    ui_manager_display_message(NULL, "SETUP COMPLETE",  "This scanner is ready for use", NULL);
    ui_manager_play_sound(UI_SOUND_CHECKIN);
    show_idle_state();
    
    return ESP_OK;
}

void app_main(void) {
    esp_err_t ret;
    ret = init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Initialization failed: %s", esp_err_to_name(ret));
        handle_error_state("Initialization failed");
        return;
    }
    ESP_LOGI(TAG, "Initialization successful, proceeding with main application logic");
    ui_manager_play_sound(UI_SOUND_BOOT);
}



