#include <string.h>
#include "mp3_player.h"
#include "driver/uart.h"
#include "esp_log.h"

static const char *TAG = "MP3_PLAYER";

// Configuration defines
#define MP3_TX_PIN 25
#define MP3_RX_PIN 26
#define MP3_UART_NUM 2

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
    // Per manual and working examples, Len = number of data bytes + 2 (for CMD and Len fields themselves)
    // For a command with no data, len = 2. For a command with 1 data byte, len = 3.
    packet[1] = data_len + 2;
    packet[2] = command;

    if (data && data_len > 0) {
        memcpy(&packet[3], data, data_len);
    }

    packet[3 + data_len] = 0xEF; // End byte

    uart_write_bytes(MP3_UART_NUM, (const char *)packet, data_len + 4);
}

/**
 * @brief Reads a reply from the MP3 module after a query command.
 * Based on the reply format: 7E 02 00 EF 7E 03 \<cmd\> \<value\> EF
 *
 * @param expected_cmd The command byte we expect in the reply.
 * @param timeout_ms Timeout in milliseconds.
 * @return The value from the reply, or -1 on timeout or error.
 */
static int read_query_reply(uint8_t expected_cmd, uint32_t timeout_ms) {
    uint8_t b;
    int step = 0;
    uint8_t reply_cmd = 0;
    uint8_t reply_val = 0;
    TickType_t start_ticks = xTaskGetTickCount();

    while ((xTaskGetTickCount() - start_ticks) * portTICK_PERIOD_MS < timeout_ms) {
        int len = uart_read_bytes(MP3_UART_NUM, &b, 1, pdMS_TO_TICKS(20));
        if (len > 0) {
            switch (step) {
                case 0: if (b == 0x7E) step = 1; break;
                case 1: if (b == 0x02) step = 2; else step = 0; break; // Len of ack
                case 2: if (b == 0x00) step = 3; else step = 0; break; // Ack CMD=0x00
                case 3: if (b == 0xEF) step = 4; else step = 0; break; // End of ack
                case 4: if (b == 0x7E) step = 5; else step = 0; break; // Start of data reply
                case 5: /* ignore len */ step = 6; break;
                case 6: reply_cmd = b; step = 7; break;
                case 7:
                    reply_val = b;
                    if (reply_cmd == expected_cmd) {
                        // We have our value, now just consume until the final EF
                        while ((xTaskGetTickCount() - start_ticks) * portTICK_PERIOD_MS < timeout_ms) {
                           if (uart_read_bytes(MP3_UART_NUM, &b, 1, pdMS_TO_TICKS(20)) > 0 && b == 0xEF) {
                               return reply_val;
                           }
                        }
                    }
                    // If command doesn't match, or we time out waiting for EF, reset
                    step = 0;
                    break;
                default: step = 0; break;
            }
        }
    }
    return -1; // Timeout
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
    
    // Install UART driver, and get the queue.
    ESP_ERROR_CHECK(uart_driver_install(MP3_UART_NUM, 256, 256, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(MP3_UART_NUM, &uart_config));
    ESP_ERROR_CHECK(uart_set_pin(MP3_UART_NUM, MP3_TX_PIN, MP3_RX_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));

    vTaskDelay(pdMS_TO_TICKS(300));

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

void mp3_player_play_index(uint16_t index) {
    ESP_LOGI(TAG, "Playing track with global index %d", index);
    uint8_t data[] = {(uint8_t)(index >> 8), (uint8_t)(index & 0xFF)};
    send_command(0x41, data, sizeof(data));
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

void mp3_player_volume_up(void) {
    ESP_LOGI(TAG, "Volume Up");
    send_command(0x05, NULL, 0);
}

void mp3_player_volume_down(void) {
    ESP_LOGI(TAG, "Volume Down");
    send_command(0x06, NULL, 0);
}

void mp3_player_pause(void) {
    ESP_LOGI(TAG, "Pausing playback");
    send_command(0x02, NULL, 0);
}

void mp3_player_resume(void) {
    ESP_LOGI(TAG, "Resuming playback");
    send_command(0x01, NULL, 0);
}

void mp3_player_next(void){
    ESP_LOGI(TAG, "Next track");
    send_command(0x03, NULL, 0);
}

void mp3_player_prev(void){
    ESP_LOGI(TAG, "Previous track");
    send_command(0x04, NULL, 0);
}

void mp3_player_stop(void) {
    ESP_LOGI(TAG, "Stopping playback");
    send_command(0x0E, NULL, 0);
}

void mp3_player_sleep(void) {
    ESP_LOGI(TAG, "Setting module to sleep");
    uint8_t data[] = {0x03};
    send_command(0x35, data, sizeof(data));
}

void mp3_player_wake(void) {
    ESP_LOGI(TAG, "Waking up module");
    uint8_t data[] = {0x02};
    send_command(0x35, data, sizeof(data));
}

void mp3_player_reset(void) {
    ESP_LOGI(TAG, "Resetting module");
    uint8_t data[] = {0x05};
    send_command(0x35, data, sizeof(data));
}

int mp3_player_get_status(void) {
    send_command(0x10, NULL, 0);
    return read_query_reply(0x10, 100);
}

int mp3_player_get_volume(void) {
    send_command(0x11, NULL, 0);
    return read_query_reply(0x11, 100);
}

int mp3_player_get_online_device(void) {
    send_command(0x18, NULL, 0);
    return read_query_reply(0x18, 150);
}

