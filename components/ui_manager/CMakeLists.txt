# Registers this directory and its contents as a build component.
idf_component_register(
    SRCS            "ui_manager.c"
    INCLUDE_DIRS    "include"
    REQUIRES        driver log freertos ssd1306 mp3_player esp_driver_gpio
)