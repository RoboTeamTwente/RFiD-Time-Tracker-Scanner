#ifndef HTTP_SERVER_H
#define HTTP_SERVER_H
#include "esp_http_server.h"
#include <stddef.h>

/*
* Type definition of an incomming API request
*/
typedef struct {
    char* body;
    size_t length;
} http_request_t;

/*
*   @brief starts the HTTP server
*/
esp_err_t init_http_server();



/*
*   @brief Initializes all http requests
*/
esp_err_t init_API(httpd_handle_t* server);

#endif