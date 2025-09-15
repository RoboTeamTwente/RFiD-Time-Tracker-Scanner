#include "ui_manager.h"
#include "esp_log.h"

#include "include/ui_manager.h"
#include "ssd1306.h"
#include "mp3_player.h"
#include "driver/gpio.h"
#include <string.h>

#define GPIO_RED 16
#define GPIO_GREEN 2
#define GPIO_BLUE 4
#define MAX_LINE_CHARATERS 16

static const char *TAG = "UI_MANAGER";
SSD1306_t display;

esp_err_t ui_manager_init_oled(void) {
    #if CONFIG_I2C_INTERFACE
        ESP_LOGI(TAG, "INTERFACE is i2c");
        ESP_LOGI(TAG, "CONFIG_SDA_GPIO=%d",CONFIG_SDA_GPIO);
        ESP_LOGI(TAG, "CONFIG_SCL_GPIO=%d",CONFIG_SCL_GPIO);
        ESP_LOGI(TAG, "CONFIG_RESET_GPIO=%d",CONFIG_RESET_GPIO);
        i2c_master_init(&display, CONFIG_SDA_GPIO, CONFIG_SCL_GPIO, CONFIG_RESET_GPIO);
    #else
        #error "Only I2C interface is supported currently."
    #endif // CONFIG_I2C_INTERFACE
    #if CONFIG_FLIP
        display._flip = true;
        ESP_LOGW(TAG, "Flip upside down");
    #endif
    
    #if CONFIG_SSD1306_128x64
        ESP_LOGI(TAG, "Panel is 128x64");
        ssd1306_init(&display, 128, 64);
    #else 
        #error "Only 128x64 panel is supported."
    #endif // CONFIG_SSD1306_128x64
    ssd1306_clear_screen(&display, false);
    ssd1306_contrast(&display, 0xff);
    ssd1306_display_text(&display, 0, "OLED Initialized", 16, true);
    vTaskDelay(1000 / portTICK_PERIOD_MS);
    return ESP_OK;
}

void ui_manager_init_led(void){
    gpio_config_t led_config = {
        .pin_bit_mask = (1ULL << GPIO_BLUE) | (1ULL << GPIO_GREEN) | (1ULL << GPIO_RED),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&led_config));


}
    
esp_err_t ui_manager_init(void) {
    esp_err_t ret = ui_manager_init_oled();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize OLED: %s", esp_err_to_name(ret));
        return ret;
    }
    mp3_player_init();
    ui_manager_init_led();
    return ESP_OK;
}
void ui_manager_play_sound(ui_sound_t sound) {
    switch (sound) {
        case UI_SOUND_CHECKIN:
            mp3_player_play_track(1, 1);
            break;
        case UI_SOUND_CHECKOUT:
            mp3_player_play_track(1, 2);
            break;
        case UI_SOUND_BOOT:
            mp3_player_play_track(1, 3);
            break;
        case UI_SOUND_SHUTDOWN:
            mp3_player_play_track(1, 4);
            break;
        case UI_SOUND_ERROR:
            mp3_player_play_track(1, 5);
            break;
        case UI_SOUND_REGISTRATION_SUCCESS:
            mp3_player_play_track(1, 6);
            break;
        default:
            ESP_LOGW(TAG, "Unknown sound requested");
            break;
    }
}



void ui_manager_set_led_color(led_color_t color) {
        gpio_set_level(GPIO_RED,0);
        gpio_set_level(GPIO_BLUE,0);
        gpio_set_level(GPIO_GREEN,0);
        switch (color) {
            case LED_COLOR_RED:
                gpio_set_level(GPIO_RED,1);
                break;
            case LED_COLOR_BLUE:
                gpio_set_level(GPIO_BLUE,1);
                break;
            case LED_COLOR_GREEN:
                gpio_set_level(GPIO_GREEN,1);
                break;
            case LED_COLOR_PURPLE:
                gpio_set_level(GPIO_BLUE,1);
                gpio_set_level(GPIO_RED,1);
                break;
            case LED_COLOR_WHITE:
                gpio_set_level(GPIO_BLUE,1);
                gpio_set_level(GPIO_RED,1);
                gpio_set_level(GPIO_GREEN,1);
                break;
            case LED_COLOR_OFF:
                break;
        }
}


void ui_manager_display_message(const char* line1, const char* line2, const char* line3, const char* line4) {
    ui_manager_clear_display();
    const char *lines[] = { line1, line2, line3, line4 };
    char *updated_lines[4] = {malloc(strlen(line1)), malloc(strlen(line2)), malloc(strlen(line3)), malloc(strlen(line4))};
    for(int i = 0; i<4; i++){
        strcpy(updated_lines[i], lines[1]);
    }
    for(int i = 0; i<4; i++){
        size_t len = strlen(lines[0]);
        int amount_lines = len / MAX_LINE_CHARATERS;

        if(i==3 && amount_lines > 0){
            //TODO: throw error
        }
        for(int j = 0; j < amount_lines; j++){
            size_t len = strlen(lines[i+1]);
            char *buffer = malloc(MAX_LINE_CHARATERS + len + 1);

            strncpy(buffer,lines[i], MAX_LINE_CHARATERS);
            strcat(buffer, lines[i+1]);
            memmove(updated_lines[i], updated_lines[i] + 12, strlen(updated_lines[i] + 12) + 1);
            free(updated_lines[i]);
            updated_lines[i] = buffer;
        }
    }

    if (updated_lines[0] != NULL) {
        ssd1306_display_text(&display, 0, line1, strlen(line1), false);
        free(updated_lines[0]);
    } 
    if (updated_lines[1] != NULL) {
        ssd1306_display_text(&display, 1, line2, strlen(line2), false);
        free(updated_lines[1]);

    }
    if (updated_lines[2] != NULL) {
        ssd1306_display_text(&display, 2, line3, strlen(line3), false);
        free(updated_lines[2]);

    }
    if (updated_lines[3] != NULL) {
        ssd1306_display_text(&display, 3, line4, strlen(line4), false);
        free(updated_lines[3]);

    }
}

void ui_manager_clear_display(void) {
    ssd1306_clear_screen(&display, false);
}

