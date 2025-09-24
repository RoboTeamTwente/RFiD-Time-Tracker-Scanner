#ifndef NETWORKING_H
#define NETWORKING_H

#include "esp_err.h"
#include "esp_http_client.h"


/**
 * @brief A structure to hold the results of an HTTP request. 
 */
typedef struct {
    int status_code;
    /**
     * @brief A dynamically allocated string containing the JSON response body.
     * @note The caller of the function that populates this struct is responsible
     * for freeing this memory using free().
     */
    char *body;

    size_t content_length;
} http_response_t;


/**
 * @brief Initializes the networking components, including WiFi.
 * @param ssid The SSID of the WiFi network to connect to.
 * @param password The password of the WiFi network to connect to.
 */
esp_err_t networking_init_wifi(const char* ssid, const char* password);


/**
 * @brief Sends an HTTP request to the specified URL with the given data and request type.
 * @param url The URL to send the request to.
 * @param data The JSON data to include in the request body.
 * @param http_request_type The HTTP method to use (e.g., HTTP_METHOD_POST, HTTP_METHOD_GET).
 * @param response A pointer to an http_response_t struct that will be populated with the response
 */
esp_err_t networking_send_http_request(const char* url, const char* data, esp_http_client_method_t http_request_type,http_response_t* response);

#endif