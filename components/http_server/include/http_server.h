#ifndef HTTP_SERVER_H
#define HTTP_SERVER_H
#include "esp_http_server.h"
#include <stddef.h>



/** 
* @brief Callback function for when credentials are received
*/
typedef esp_err_t (credentials_callback) (char* credentials);

/**
* @brief starts the wifi access point
*/
esp_err_t init_wifi_ap();

/**
*   @brief starts the HTTP server
*/
esp_err_t init_http_server(credentials_callback* callback);



/**
*   @brief Initializes all http requests
*/
esp_err_t init_API(httpd_handle_t* server, credentials_callback* callback);


#endif