#include "ui_manager.h"
#include "esp_log.h"

#include "ssd1306.h"
#include "mp3_player.h"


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
    
esp_err_t ui_manager_init(void) {
    esp_err_t ret = ui_manager_init_oled();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize OLED: %s", esp_err_to_name(ret));
        return ret;
    }
    mp3_player_init();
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
}

void ui_manager_set_led_off(void) {
}

void ui_manager_display_message(const char* line1, const char* line2, const char* line3, const char* line4) {
    ui_manager_clear_display();
    if (line1 != NULL) {
        ssd1306_display_text(&display, 0, line1, strlen(line1), false);
    } 
    if (line2 != NULL) {
        ssd1306_display_text(&display, 1, line2, strlen(line2), false);
    }
    if (line3 != NULL) {
        ssd1306_display_text(&display, 2, line3, strlen(line3), false);
    }
    if (line4 != NULL) {
        ssd1306_display_text(&display, 3, line4, strlen(line4), false);
    }
}

void ui_manager_clear_display(void) {
    ssd1306_clear_screen(&display, false);
}

