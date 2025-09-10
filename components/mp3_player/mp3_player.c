#include <string.h>
#include "mp3_player.h"
#include "driver/uart.h"
#include "esp_log.h"

static const char *TAG = "MP3_PLAYER";

#define MP3_TX_PIN 26
#define MP3_RX_PIN 25
#define MP3_UART_NUM 1


// Command structure according to the manual
// Start(0x7E) + Length + Command + Data + End(0xEF)

/**
 * @brief Sends a command packet to the MP3 player module.
 *
 * @param command The command byte.
 * @param data Pointer to the data bytes.
 * @param data_len Length of the data.
 */
static void send_command(uint8_t command, const uint8_t *data, uint8_t data_len) {
    uint8_t packet[10]; // Max packet size is small
    if (data_len + 4 > sizeof(packet)) {
        ESP_LOGE(TAG, "Command data too long");
        return;
    }

    packet[0] = 0x7E; // Start byte
    packet[1] = data_len + 2; // Length of CMD + Data
    packet[2] = command;

    if (data && data_len > 0) {
        memcpy(&packet[3], data, data_len);
    }

    packet[3 + data_len] = 0xEF; // End byte

    uart_write_bytes(MP3_UART_NUM, (const char *)packet, data_len + 4);
}

void mp3_player_init(void) {
    const uart_config_t uart_config = {
        .baud_rate = 9600,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    // We won't use a buffer for receiving data from the UART
    ESP_ERROR_CHECK(uart_driver_install(MP3_UART_NUM, 256, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(MP3_UART_NUM, &uart_config));
    ESP_ERROR_CHECK(uart_set_pin(MP3_UART_NUM, MP3_TX_PIN, MP3_RX_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));

    // Select TF card as the storage device
    uint8_t select_tf[] = {0x01};
    send_command(0x35, select_tf, sizeof(select_tf));
    vTaskDelay(pdMS_TO_TICKS(200)); // Allow time for the module to process
    ESP_LOGI(TAG, "MP3 Player Initialized and TF card selected.");
}

void mp3_player_play_track(uint8_t folder, uint8_t track) {
    ESP_LOGI(TAG, "Playing track %d from folder %d", track, folder);
    uint8_t data[] = {folder, track};
    send_command(0x42, data, sizeof(data));
}

void mp3_player_set_volume(uint8_t volume) {
    if (volume > 30) {
        volume = 30;
        ESP_LOGW(TAG, "Volume capped at 30");
    }
    ESP_LOGI(TAG, "Setting volume to %d", volume);
    uint8_t data[] = {volume};
    send_command(0x31, data, sizeof(data));
}


void mp3_player_pause(void) {
    ESP_LOGI(TAG, "Pausing playback");
    send_command(0x02, NULL, 0);
}

void mp3_player_resume(void) {
    ESP_LOGI(TAG, "Resuming playback");
    send_command(0x01, NULL, 0);
}



void mp3_player_stop(void) {
    ESP_LOGI(TAG, "Stopping playback");
    send_command(0x0E, NULL, 0);
}
