#include <stdio.h>

#include "scanner.h"
#include "scanner_pins.h"
#include "driver/spi_common.h"
#include "driver/gpio.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"

static const char *TAG = "SCANNER";


// esp_err_t input_handler_init(input_handler_tag_scanned_cb_t callback){
//     spi_bus_config_t buscfg = {
//         .mosi_io_num = PIN_NUM_MOSI, //Host to Device transmission
//         .miso_io_num = PIN_NUM_MISO, //Device to Host transmission
//         .sclk_io_num = PIN_NUM_CLK,  //the clock
//         .quadwp_io_num = -1, //write protect signal pin - not used
//         .quadhd_io_num = -1, //hold (pause communication) signal pin - not used
//     }
//     spi_bus_initialize(HSPI_HOST, &buscfg, 1); // argument 3 for if dma is used

//     spi_device_interface_config_t devcfg = {
//         .clock_speed_hz = 1*1000*1000, 
//         .mode = 0, //Mode, does not really matter, data is sampled on the rising edge of clock pulse 
//         .spics_io_num = PIN_NUM_CS //whom the SPI is talking
//         .queue_size = 7,
//     };
//     spi_bus_add_device(HSPI_HOST, &devcfg, &rfid);

    
    

// }

// void scan_task(){
//     /* Declare a variable to hold the created event group. */
//     EventGroupHandle_t scan_event;
//     EventBits_t scan_bits;
//     int scanbit = 1;


//     /* Attempt to create the event group. */
//     scan_event = xEventGroupCreate();

//     /* Was the event group created successfully? */
//     if( scan_event == NULL )
//     {
//         /* The event group was not created because there was insufficient
//            FreeRTOS heap available. */
//            return error;
//     }


//     const TickType_t xTicksToWait = 100 / portTICK_PERIOD_MS;

//     while(true){
//         scan_bits = xEventGroupWaitBits(scan_event,scanbit, pdTRUE, pdFALSE, portMAX_DELAY);
//         if()
//     }



// }

// input_handler_tag_scanned_cb_t scanner_callback(){


// }

