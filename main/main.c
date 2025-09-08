#include "config_manager.h"
#include "esp_log.h"
#include "networking.h"
#include <stdio.h>
#include "JSONParser.h"
// #include "esp_http_client.h"



#define WIFI_SSID      "RoboTeam Twente"
#define WIFI_PASSWORD  "Oranjebal1"

static const char *TAG = "MAIN";

void app_main(void) {
    char* exampleJSON = "{\"name\":\"John\",\"last_name\":\"Doe\",\"state\":\"checked_in\",\"hours_today\":5,\"hours_week\":20}";
    parsed_response_t parsedResponse = {0};
    http_response_t httpResponse = {
        .status_code = 200,
        .body = exampleJSON,
        .content_length = strlen(exampleJSON)
    };
    esp_err_t err = JSONParser_parse_server_response(&httpResponse, &parsedResponse);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to parse server response: %s", esp_err_to_name(err));
    } else {
        ESP_LOGI(TAG, "Parsed Response - Name: %s, Last Name: %s, State: %d, Hours Today: %d, Hours Week: %d",
                 parsedResponse.name, parsedResponse.last_name, parsedResponse.state,
                 parsedResponse.hours_today, parsedResponse.hours_week);
        // Free allocated strings
        free((char*)parsedResponse.name);
        free((char*)parsedResponse.last_name);
    }
}