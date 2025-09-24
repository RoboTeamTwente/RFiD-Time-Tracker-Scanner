/**
 * @file healthcheck.h
 * @brief Header file for the health check mechanism.
 * 
 * This component spawns a dedicated task that periodically performs HTTP GET requests to a specified URL.
 * The health status is updated based on the success or failure of these requests.
 * The health status can be monitored by other components to determine the overall system health.
 */

#ifndef HEALTHCHECK_H
#define HEALTHCHECK_H

#include "esp_err.h"
#include "networking.h"

/**
 * @struct healthcheck_config_t
 * @brief Configuration structure for the health check mechanism.
 * 
 * An instance of this structure must be provided to the healthcheck_init function to configure the health check task.
 */
typedef struct {
    const char* target_url;   // URL to perform the health check against
    uint32_t interval_ms;     // Interval between health checks in milliseconds
    volatile bool* healthy;    // Pointer to a boolean indicating current health status
    char* scanner_id;         // Unique identifier for the scanner device
} healthcheck_config_t;
    
/**
 * @brief Initializes the health check mechanism.
 * This function sets up a dedicated task that performs periodic health checks. The function is non-blocking and returns immediately. It shoulkd be called once during system initialization.
 * @param[in] config Pointer to a healthcheck_config_t structure containing the configuration parameters.
 * @return
 *  - ESP_OK on successful initialization.
 * - ESP_ERR_INVALID_ARG if the provided configuration is invalid.
 * - ESP_ERR_NO_MEM if memory allocation for the health check task fails.
 * @note The health check task will run indefinitely until the system is reset or powered off.
 */
esp_err_t healthcheck_init(healthcheck_config_t* config);

#endif // HEALTHCHECK_H