#ifndef NETWORKING_H
#define NETWORKING_H

#include "esp_err.h"


/**
 * @brief A structure to hold the results of an HTTP request. 
 */
typedef struct {
    char status_code;
    /**
     * @brief A dynamically allocated string containing the JSON response body.
     * @note The caller of the function that populates this struct is responsible
     * for freeing this memory using free().
     */
    char *body;
} http_response_t;


/**
 * @brief Initializes the networking components, including WiFi.
 * @param ssid The SSID of the WiFi network to connect to.
 * @param password The password of the WiFi network to connect to.
 */
esp_err_t networking_init(const char* ssid, const char* password);

esp_err_t networking_send_http_request(const char* url, const char* data, http_response_t* response);

#endif