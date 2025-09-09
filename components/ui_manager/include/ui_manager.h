#ifndef UI_MANAGER_H
#define UI_MANAGER_H

#include "esp_err.h"
#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Enumeration of predefined sounds the UI can play.
 *
 * These represent the semantic meaning of the feedback, not the sound itself.
 */
typedef enum {
    UI_SOUND_CHECKIN,
    UI_SOUND_CHECKOUT,
    UI_SOUND_BOOT,
    UI_SOUND_SHUTDOWN,
    UI_SOUND_ERROR,
    UI_SOUND_REGISTRATION_SUCCESS,
} ui_sound_t;

/**
 * @brief Predefined colors for the RGB status LED.
 */
typedef enum {
    LED_COLOR_RED,
    LED_COLOR_GREEN,
    LED_COLOR_BLUE,
    LED_COLOR_PURPLE,
    LED_COLOR_OFF,
} led_color_t;


/**
 * @brief Initializes the UI manager and all its hardware (OLED, LED, Beeper).
 * Assumes static pin configuration as defined in the implementation.
 * @return esp_err_t ESP_OK on success, or an error code if a peripheral fails to initialize.
 */
esp_err_t ui_manager_init(void);

/**
 * @brief Plays one of the predefined sounds.
 *
 * @param sound The sound to play from the ui_sound_t enum.
 */
void ui_manager_play_sound(ui_sound_t sound);

/**
 * @brief Sets the color of the RGB status LED.
 *
 * @param color The led_color_t enum value representing the desired color.
 * A color of LED_COLOR_OFF will effectively turn the LED off.
 */
void ui_manager_set_led_color(led_color_t color);

/**
 * @brief Explicitly turns the RGB LED off.
 */
void ui_manager_set_led_off(void);

/**
 * @brief Displays up to four lines of text on the OLED screen.
 *
 * Pass NULL or an empty string "" for any line you want to keep blank.
 *
 * @param line1 Text for the first line.
 * @param line2 Text for the second line.
 * @param line3 Text for the third line.
 * @param line4 Text for the fourth line.
 */
void ui_manager_display_message(const char* line1, const char* line2, const char* line3, const char* line4);

/**
 * @brief Clears the entire OLED screen.
 */
void ui_manager_clear_display(void);


#endif // UI_MANAGER_H