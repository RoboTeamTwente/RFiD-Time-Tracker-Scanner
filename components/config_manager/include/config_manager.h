#ifndef CONFIG_MANAGER_H
#define CONFIG_MANAGER_H

#include "esp_err.h"
#include "nvs.h"
#include <stddef.h> // For size_t




/**
 * @brief Initializes the configuration manager and the underlying NVS partition.
 *
 * This function must be called once on startup before any other function in this
 * component.
 * @param is_setup pointer to a bool that represents if it is in setup or not.
 * @return esp_err_t ESP_OK on success, or an error code on failure.
 */
esp_err_t config_manager_init(int* is_setup);

/**
 * @brief Sets or modifies a configuration value in persistent storage.
 *
 * If the key does not exist, it will be created. If it already exists, its
 * value will be overwritten.
 *
 * @param key The null-terminated string key for the setting.
 * (Note: NVS keys are limited to a max of 15 characters).
 * @param value The null-terminated string value to store.
 * @return esp_err_t ESP_OK on success, or an error code on failure.
 */
esp_err_t config_manager_set_value(const char* key, const char* value);

/**
 * @brief Retrieves a configuration value from persistent storage.
 *
 * @param key The null-terminated string key for the setting.
 * @param[out] buffer The buffer to write the retrieved value into.
 * @param[inout] length A pointer to the size of the provided buffer. On successful
 * return, this will be updated with the actual length of
 * the string copied (including null terminator). If the
 * buffer is too small, the function returns an error, and
 * this value is updated with the required buffer size.
 *
 * @return esp_err_t ESP_OK on success, ESP_ERR_NVS_NOT_FOUND if the key doesn't
 * exist, or another error code on failure.
 */
esp_err_t config_manager_get_value(const char* key, char* buffer, size_t* length);


/**
 * @brief Retrieves WiFi credentials (SSID and password) from persistent storage.
 *
 * This function calls the underlying config_manager_get_value() twice to retrieve
 * the SSID and password.
 *
 * @param ssid_buffer A buffer to store the retrieved WiFi SSID.
 * @param ssid_buffer_size The size of the ssid_buffer.
 * @param password_buffer A buffer to store the retrieved WiFi password.
 * @param password_buffer_size The size of the password_buffer.
 * @return esp_err_t ESP_OK on a successful heist, or an error code if the mission is compromised.
 */
esp_err_t config_manager_get_wifi_credentials(char* ssid_buffer, size_t ssid_buffer_size, char* password_buffer, size_t password_buffer_size);

#endif // CONFIG_MANAGER_H