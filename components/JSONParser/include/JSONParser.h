#ifndef JSON_PARSER_H
#define JSON_PARSER_H

#include "networking.h" // For the http_response_t type
#include "esp_err.h"
#include <stdbool.h>
#include "cJSON.h"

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

/**
 * @brief Structured representation of a parsed server response.
 * This structure is filled by the JSONParser after interpreting
 * the raw JSON from the server.
 * The caller is responsible for freeing any dynamically allocated
 * memory within this struct (e.g., the 'name' string).
 */
typedef struct {
    const char* name; // Dynamically allocated string; must be freed by caller.
    const state_t state; // One of the state_t enum values.
    const int hours_today; 
    const int hours_week;
} parsed_server_response_t;


/**
 * @brief Structured representation of parsed WiFi and server credentials.
 * The caller is responsible for freeing any dynamically allocated
 * memory within this struct (e.g., the strings).
 */
typedef struct {
    const char* scanner_id; // Dynamically allocated string; must be freed by caller.
    const char* ssid; // Dynamically allocated string; must be freed by caller.
    const char* password; // Dynamically allocated string; must be freed by caller.
    const char* server_url; // Dynamically allocated string; must be freed by caller.
} parsed_credentials_t;
/**
 * @brief Parses the raw JSON body from an HTTP response.
 *
 * This function interprets the JSON string and populates a structured
 * parsed_server_response_t object, making it easy for the application to act on
 * the server's response without dealing with the complexities of JSON.
 *
 * @param[in] http_resp The raw HTTP response from the connection_manager.
 * @param[out] parsed_out A pointer to a parsed_server_response_t struct that will be
 * filled with the parsed data.
 *
 * @return esp_err_t ESP_OK if the JSON was successfully parsed (even if the
 * logical outcome was a failure), or an error code if the input was invalid.
 */
esp_err_t JSONParser_parse_server_response(const http_response_t* http_response, parsed_server_response_t* parsed_out);


/**
 * @brief Parses the raw JSON body from an HTTP response containing WiFi and server credentials.
 * 
 * This function interprets the JSON string and populates a structured representation
 * of the credentials, making it easy for the application to use them without dealing
 * with the complexities of JSON.
 *
 * @param[in] http_response_body The raw JSON body from the HTTP response. This is a `char` pointer even though it doesn't align with the `http_response_t` struct for flexibility.
 * @param[out] parsed_out A pointer to a parsed_credentials_t struct that will be
 * filled with the parsed data.
 *
 * @return esp_err_t ESP_OK if the JSON was successfully parsed, or an error code
 * if the input was invalid.
 */
esp_err_t JSONParser_parse_credentials(const char* http_response_body, parsed_credentials_t* parsed_out);

/**
 * @brief Parses the "state" field from the JSON object
 * @param[in] root The cJSON object containing the item.
 * @param[in] item The key of the item to parse.
 * @param[out] state Pointer to the destination state_t variable.
 * @return esp_err_t ESP_OK on success, or an error code on failure.
 */
esp_err_t JSONParser_parse_response_state(cJSON* root, char* item, state_t *state);



/**
 * @brief Helper function to copy a string value from a cJSON object to a destination pointer.
 *       Allocates memory for the destination string, which must be freed by the caller.
 * @param[in] root The cJSON object containing the item.
 * @param[in] item The key of the item to copy.
 * @param[out] dest Pointer to the destination string pointer.
 * @return esp_err_t ESP_OK on success, or an error code on failure.
 * 
 */
esp_err_t JSONParser_copy_string(cJSON* root, char* item, char** dest);

/**
 * @brief Helper function to copy an integer value from a cJSON object to a destination pointer.
 * @param[in] root The cJSON object containing the item.
 * @param[in] item The key of the item to copy.
 * @param[out] dest Pointer to the destination integer.
 * @return esp_err_t ESP_OK on success, or an error code on failure.
 */
esp_err_t JSONParser_copy_int(cJSON* root, char* item, int* dest);

#endif // JSON_PARSER_H