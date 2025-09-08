#ifndef INPUT_HANDLER_H
#define INPUT_HANDLER_H

#include "esp_err.h"
#include <stdint.h>
#include "driver/spi_master.h"


/**
 * @brief Handle for the SPI device
 */
spi_device_handle_t rfid;

/**
 * @brief Defines the function pointer type for the tag scanned callback.
 *
 * Any function that handles a scanned tag must match this signature.
 * The input handler will provide the tag ID as a null-terminated hex string.
 *
 * @param tag_id_str A string representing the unique ID of the scanned tag (e.g., "1A2B3C4D").
 */
typedef void (*input_handler_tag_scanned_cb_t)(const char* tag_id_str);

/**
 * @brief Initializes the input handler component.
 *
 * This function sets up the underlying hardware (e.g., SPI for an RFID reader)
 * and starts a dedicated task to poll for new tags.
 *
 * @param callback The function to be called whenever a new tag is successfully scanned.
 * @return esp_err_t ESP_OK on success, or an error code on failure.
 */
esp_err_t input_handler_init(input_handler_tag_scanned_cb_t callback);


#endif // INPUT_HANDLER_H