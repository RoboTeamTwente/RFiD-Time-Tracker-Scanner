#include <stdio.h>
#include "driver/spi_master.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "driver/rc522_spi.h"
#include "rc522_picc.h"
#include "scanner.h"
#include "scanner_pins.h"

static const char *TAG = "SCANNER";
static scanner_callback_t on_card_scanned = NULL;


void scanner_event_handler(void *arg, esp_event_base_t base, int32_t event_id, void *data){
    rc522_picc_state_changed_event_t *event = (rc522_picc_state_changed_event_t *)data;
    rc522_picc_t *picc = event->picc; // get card ID, also know as PICC (Proximity Integrated Circuit Card)

    switch(picc->state){
        case RC522_PICC_STATE_ACTIVE:
            rc522_picc_print(picc); // picc has a uid (uint8_t[]) and a lenght (uint8)
            on_card_scanned(picc->uid.value, picc->uid.length); // call user defined callback

            break;
        case RC522_PICC_STATE_IDLE:
            if(event->old_state >= RC522_PICC_STATE_ACTIVE){ESP_LOGE(TAG, "Card has been removed");}
            break;
        default:
            break;
    }
    return;
}



  

esp_err_t input_handler_init(scanner_callback_t callback) {
    ESP_LOGI(TAG, "Starting RC522...");
    if (callback == NULL) {
        ESP_LOGE(TAG, "Callback function is NULL");
        return ESP_ERR_INVALID_ARG;
    }
    on_card_scanned = callback;
    rc522_spi_config_t driver_config = {
        .host_id = SPI3_HOST,
        .bus_config = &(spi_bus_config_t){
            .miso_io_num = MISO_PIN, 
            .mosi_io_num = MOSI_PIN,
            .sclk_io_num = SCK_PIN,
        },
        .dev_config = {
            .spics_io_num = SDA_PIN,
        },
        .rst_io_num = RST_PIN,
    };


    rc522_driver_handle_t driver;
    rc522_handle_t scanner;

    esp_err_t err = rc522_spi_create(&driver_config, &driver);
     if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed creating the SPI bus: %s",esp_err_to_name(err));
        return err;
     }

    err = rc522_driver_install(driver);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed setting up the driver: %s",esp_err_to_name(err));
        return err;
     }

    rc522_config_t scanner_config = {
        .driver = driver,
    };

    err = rc522_create(&scanner_config, &scanner);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed creating the scanner object: %s",esp_err_to_name(err));
        return err;
     }
    err = rc522_register_events(scanner, RC522_EVENT_PICC_STATE_CHANGED, scanner_event_handler, NULL);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed registering the event: %s",esp_err_to_name(err));
        return err;
     }
    err = rc522_start(scanner);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed starting the scanner: %s",esp_err_to_name(err));
        return err;
     }
    ESP_LOGI(TAG, "RC522 has started");
    return err;



}