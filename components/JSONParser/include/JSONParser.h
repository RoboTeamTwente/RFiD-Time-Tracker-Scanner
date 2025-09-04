#ifndef JSON_PARSER_H
#define JSON_PARSER_H

#include "networking.h" // For the http_response_t type
#include "esp_err.h"
#include <stdbool.h>

/**
 * @brief Enumeration of possible outcomes from parsing a server response.
 */
typedef enum {
    PARSED_RESPONSE_SUCCESS,      // Access granted.
    PARSED_RESPONSE_FAILURE,      // Access denied or card not found.
    PARSED_RESPONSE_ERROR,        // Server error or malformed request.
    PARSED_RESPONSE_INVALID,      // The JSON was malformed or missing required fields.
} parsed_response_status_t;

typedef enum {
    STATE_CHECKED_IN,
    STATE_CHECKED_OUT,
    STATE_REGISTER,
} state_t;

typedef struct {
    const char* name;
    const char* last_name;
    const state_t state;
    const char hours_today;
    const char hours_week;
} parsed_response_t;
/**
 * @brief Parses the raw JSON body from an HTTP response.
 *
 * This function interprets the JSON string and populates a structured
 * parsed_response_t object, making it easy for the application to act on
 * the server's response without dealing with the complexities of JSON.
 *
 * @param http_resp The raw HTTP response from the connection_manager.
 * @param parsed_out A pointer to a parsed_response_t struct that will be
 * filled with the parsed data.
 *
 * @return esp_err_t ESP_OK if the JSON was successfully parsed (even if the
 * logical outcome was a failure), or an error code if the input was invalid.
 */
esp_err_t JSONParser_parse_server_response(const http_response_t* http_response, parsed_response_t* parsed_out);


#endif // JSON_PARSER_H