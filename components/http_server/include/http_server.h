#ifndef HTTP_SERVER_H
#define HTTP_SERVER_H
#include "esp_http_server.h"
#include <stddef.h>

/** 
* @brief Callback function for when HTTP requests are received
*/
typedef esp_err_t (http_request_callback) (char* body);


/**
 * @brief Configuration structure for enabling/disabling specific HTTP server endpoints.
 * Each field is a pointer to a callback function that handles the corresponding endpoint.
 * If a pointer is NULL, that endpoint is disabled.
 */
typedef struct {
    const http_request_callback* reset_endpoint;
    const http_request_callback* config_endpoint;
} http_server_endpoint_config_t;


/**
* @brief starts the wifi access point
*/
esp_err_t networking_init_ap();

/**
*   @brief starts the HTTP server
*/
esp_err_t init_http_server(http_server_endpoint_config_t* config);



/**
*   @brief Initializes all http requests
*/
esp_err_t init_API(httpd_handle_t* server, http_server_endpoint_config_t* config);


#endif