#include "JSONParser.h"
#include "cJSON.h"
#include "config_manager.h"
#include "esp_err.h"
#include "esp_log.h"
#include "healthcheck.h"
#include "http_server.h"
#include "networking.h"
#include "scanner.h"
#include "ui_manager.h"
#include <stdio.h>
// #include "esp_http_client.h"

static const char *TAG = "MAIN";

#define api_body_template "{\"card_id\":\"%s\",\"device_id\":\"%s\"}"
#define SCAN_END_DELAY_MS 2000

char scanner_id[32];                // Unique identifier for this scanner device
char scan_url_endpoint[128];        // Server endpoint for scan HTTP requests
char healthcheck_url_endpoint[128]; // Server endpoint for health check HTTP
                                    // requests
char ssid[32];
char password[64];

bool is_device_healthy = false;
// function signatures
void superloop(void);
esp_err_t init(void);

void show_idle_state(void) {
  ui_manager_clear_display();
  ui_manager_set_led_color(LED_COLOR_WHITE);
  ui_manager_display_message(NULL, "READY", "Please scan your card", NULL);
  ESP_LOGI(TAG, "System is idle and ready for scans");
}

void handle_error_state(const char *message) {
  ESP_LOGE(TAG, "%s", message);
  ui_manager_display_message(NULL, "ERROR", message, NULL);
  ui_manager_set_led_color(LED_COLOR_RED);
  ui_manager_play_sound(UI_SOUND_ERROR);
  vTaskDelay(pdMS_TO_TICKS(SCAN_END_DELAY_MS));
  show_idle_state();
  return;
}

void on_card_scanned(uint8_t *uid, uint8_t length) {
  ESP_LOGI(TAG, "Scanner event received: uid=%.*s", length, uid);
  if (uid == NULL) {
    ESP_LOGE(TAG, "Received NULL UID in scanner event");
    return;
  }
  if (!is_device_healthy != false) {
    handle_error_state("Cannot contact server. Try again later.");
    return;
  }
  // Send HTTP request with scanned ID
  char *uid_str = (char *)malloc(2 * length + 1);
  for (size_t i = 0; i < length; i++) {
    sprintf(&uid_str[i * 2], "%02X", uid[i]);
  }

  ESP_LOGI(TAG, "Scanned UID: %s", uid_str);
  ui_manager_display_message(NULL, "SCANNED ID:", uid_str, "Processing...");
  ui_manager_set_led_color(LED_COLOR_BLUE);
  ui_manager_play_sound(UI_SOUND_SCANNED_AWAIT);
  if (scan_url_endpoint[0] == '\0' || scanner_id[0] == '\0') {
    handle_error_state("Scanner incorrectly Configured");
    free(uid_str);
    return;
  }
  char *request_body = (char *)malloc(256);
  snprintf(request_body, 256, api_body_template, uid_str, scanner_id);
  ESP_LOGI(TAG, "Request Body: %s", request_body);
  http_response_t response = {0};
  esp_err_t ret = networking_send_http_request(scan_url_endpoint, request_body,
                                               HTTP_METHOD_POST, &response);
  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "HTTP request failed: %s", esp_err_to_name(ret));
    handle_error_state("Network error");
    free(request_body);
    return;
  }
  ESP_LOGI(TAG, "HTTP Response: %d, Body: %s", response.status_code,
           response.body ? response.body : "NULL");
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
  parsed_server_response_t parsed = {0};
  ret = JSONParser_parse_server_response(&response, &parsed);
  free(response.body);
  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "Failed to parse server response: %s", esp_err_to_name(ret));
    handle_error_state("Invalid server response");
    free(uid_str);
    return;
  }
  ESP_LOGI(TAG,
           "Parsed Response: Name=%s, State=%d, Hours Today=%d, Hours Week=%d",
           parsed.name ? parsed.name : "NULL", parsed.state, parsed.hours_today,
           parsed.hours_week);

  char *hours_today_str = malloc(24);
  char *hours_week_str = malloc(24);
  snprintf(hours_today_str, 24, "Hours Today: %d", parsed.hours_today);
  snprintf(hours_week_str, 24, "Hours This Week: %d", parsed.hours_week);
  if (parsed.state == STATE_CHECKED_IN) {
    ui_manager_display_message(
        "CHECKED IN:", parsed.name ? parsed.name : "Unknown", hours_today_str,
        hours_week_str);
    ui_manager_set_led_color(LED_COLOR_GREEN);
    ui_manager_play_sound(UI_SOUND_CHECKIN);
  } else if (parsed.state == STATE_CHECKED_OUT) {
    ui_manager_display_message(
        "CHECKED OUT:", parsed.name ? parsed.name : "Unknown", hours_today_str,
        hours_week_str);
    ui_manager_set_led_color(LED_COLOR_BLUE);
    ui_manager_play_sound(UI_SOUND_CHECKOUT);
  } else if (parsed.state == STATE_REGISTER) {
    ui_manager_display_message(
        NULL, "REGISTER USER:", parsed.name ? parsed.name : "Unknown", NULL);
    ui_manager_set_led_color(LED_COLOR_PURPLE);
    ui_manager_play_sound(UI_SOUND_REGISTRATION_SUCCESS);
  } else {
    handle_error_state("Unknown user state");
    free((char *)parsed.name);
    free(uid_str);
  }
  free((char *)parsed.name);
  free(uid_str);
  free(hours_today_str);
  free(hours_week_str);
  vTaskDelay(pdMS_TO_TICKS(SCAN_END_DELAY_MS));
  show_idle_state();
  return;
}

esp_err_t config_handler(char *body) {
  parsed_credentials_t parsed = {0};
  esp_err_t err = JSONParser_parse_credentials(body, &parsed);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "Failed to parse credentials: %s", esp_err_to_name(err));
    handle_error_state("Could not parse setup credentials.");
    return err;
  }
  // Store the parsed credentials
  err = config_manager_set_value("wifi_ssid", parsed.ssid);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "Failed to set WiFi SSID: %s", esp_err_to_name(err));
    handle_error_state("Could not set WiFi SSID.");
    return err;
  }
  err = config_manager_set_value("wifi_password", parsed.password);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "Failed to set WiFi Password: %s", esp_err_to_name(err));
    handle_error_state("Could not set WiFi Password.");
    return err;
  }
  err = config_manager_set_value("server_url", parsed.server_url);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "Failed to set Server URL: %s", esp_err_to_name(err));
    handle_error_state("Could not set Server URL.");
    return err;
  }
  err = config_manager_set_value("scanner_id", parsed.scanner_id);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "Failed to set Scanner ID: %s", esp_err_to_name(err));
    handle_error_state("Could not set Scanner ID.");
    return err;
  }
  return ESP_OK;
}

esp_err_t reset_handler(char *body) {
  ESP_LOGE(TAG, "UNIMPLEMENTED: Reset handler called");
  return ESP_OK;
}

/**
 * @brief Initializes the device in setup mode
 * NOTE: This function only sets up the functionality that does not align with
 * normal operation. The rest of the setup initialization is handled in init()
 * based on the setup flag.
 */
esp_err_t init_setup_mode(void) {
  ui_manager_display_message(NULL, "SETTING UP...", "Starting Access Point...",
                             NULL);
  esp_err_t ret = networking_init_ap();
  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "Failed to initialize networking in AP mode: %s",
             esp_err_to_name(ret));
    return ret;
  }
  return ESP_OK;
}

/**
 * @brief Initializes the device in normal operation mode
 * This includes connecting to WiFi, initializing the scanner, and preparing for
 * card scans.
 */
esp_err_t init_normal_mode(void) {
  esp_err_t ret;
  ui_manager_display_message(NULL, "SETTING UP...",
                             "Fetching Network Credentials...", NULL);
  size_t ssid_len = sizeof(ssid);
  size_t password_len = sizeof(password);
  ret = config_manager_get_wifi_credentials(ssid, &ssid_len, password,
                                            &password_len);
  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "Failed to get WiFi credentials: %s", esp_err_to_name(ret));
    return ret;
  }
  ret = config_manager_get_value("scanner_id", scanner_id,
                                 &(size_t){sizeof(scanner_id)});
  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "Failed to get device ID: %s", esp_err_to_name(ret));
    return ret;
  }
  char server_url_buffer[100];
  ret = config_manager_get_value("server_url", server_url_buffer,
                                 &(size_t){sizeof(server_url_buffer)});
  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "Failed to get server URL: %s", esp_err_to_name(ret));
    return ret;
  }
  // register_scan needs a slash at the end, healthcheck does not
  // Shit is stupid
  snprintf(scan_url_endpoint, sizeof(scan_url_endpoint), "%s/api/register_scan",
           server_url_buffer);
  snprintf(healthcheck_url_endpoint, sizeof(healthcheck_url_endpoint),
           "%s/api/healthcheck", server_url_buffer);

  ui_manager_display_message(NULL, "SETTING UP...", "Connecting to Wifi...",
                             NULL);
  ret = networking_init_wifi(ssid, password);
  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "Failed to initialize networking: %s", esp_err_to_name(ret));
    return ret;
  }
  ui_manager_display_message(NULL, "SETTING UP...", "Connecting to scanner...",
                             NULL);
  ret = input_handler_init(on_card_scanned);
  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "Failed to initialize scanner: %s", esp_err_to_name(ret));
    return ret;
  }
  size_t server_url_len = sizeof(server_url_buffer);
  ret = config_manager_get_value("server_url", server_url_buffer,
                                 &server_url_len);
  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "Failed to get server URL: %s", esp_err_to_name(ret));
    return ret;
  }
  if (healthcheck_url_endpoint[0] == '\0' || scanner_id[0] == '\0') {
    handle_error_state("Healthcheck URL or Scanner ID not configured");
    return ESP_FAIL;
  }
  healthcheck_config_t healthcheck_cfg = {.target_url =
                                              healthcheck_url_endpoint,
                                          .interval_ms = 20000, // 20 seconds
                                          .healthy = &is_device_healthy,
                                          .scanner_id = scanner_id};
  ret = healthcheck_init(&healthcheck_cfg);
  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "Failed to initialize healthcheck: %s", esp_err_to_name(ret));
    return ret;
  }
  return ESP_OK;
}

/**
 * @brief Initializes the configuration manager and networking.
 *       Retrieves WiFi credentials from non-volatile storage and initializes
 * the networking stack.
 */
esp_err_t init(void) {
  esp_err_t ret;
  int in_setup = 0;
  ret = ui_manager_init();
  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "Failed to initialize UI manager: %s", esp_err_to_name(ret));
    return ret;
  }

  ui_manager_display_message(NULL, "SETTING UP...", "Fetching Configuration...",
                             NULL);
  ret = config_manager_init(&in_setup);
  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "Failed to initialize config manager: %s",
             esp_err_to_name(ret));
    ui_manager_display_message(NULL, "ERROR", "Failed to fetch configuration",
                               NULL);
    return ret;
  }
  http_server_endpoint_config_t endpoint_config = {
      .reset_endpoint =
          in_setup != 1
              ? reset_handler
              : NULL, // Enable reset endpoint only if not in setup mode
      .config_endpoint =
          in_setup == 1 ? config_handler
                        : NULL, // Enable config endpoint only in setup mode
  };
  // this is so ugly but works
  ret = in_setup == 1 ? init_setup_mode() : init_normal_mode();

  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "Initialization failed: %s", esp_err_to_name(ret));
    ui_manager_display_message(NULL, "ERROR", "Initialization failed", NULL);
    return ret;
  }
  ret = init_http_server(&endpoint_config);
  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "Failed to initialize HTTP server: %s", esp_err_to_name(ret));
    ui_manager_display_message(NULL, "ERROR", "Failed to start HTTP server",
                               NULL);
    return ret;
  }
  ESP_LOGI(TAG, "Initialization complete");
  ui_manager_display_message(NULL, "SETUP COMPLETE",
                             "This scanner is ready for use", NULL);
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
  ESP_LOGI(TAG,
           "Initialization successful, proceeding with main application logic");
  ui_manager_play_sound(UI_SOUND_BOOT);
}
