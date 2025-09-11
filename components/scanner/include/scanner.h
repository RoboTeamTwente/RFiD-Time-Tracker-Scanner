#ifndef INPUT_HANDLER_H
#define INPUT_HANDLER_H

#include "esp_err.h"
#include "rc522.h"
#include <stdint.h>
#include "driver/spi_master.h"

typedef void (*scanner_callback_t)(uint8_t* uid, uint8_t length);

/**
 * @brief Initializes the input handler component.
 *
 * This function sets up the underlying hardware (e.g., SPI for an RFID reader)
 * and starts a dedicated task to poll for new tags.
 *
 * @param callback The function to be called whenever a new tag is successfully scanned.
 * @return esp_err_t ESP_OK on success, or an error code on failure.
 */
esp_err_t input_handler_init(scanner_callback_t callback);


#endif // INPUT_HANDLER_H