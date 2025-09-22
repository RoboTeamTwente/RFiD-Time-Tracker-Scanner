# Registers the user input/http_server component.
idf_component_register(
    SRCS            "http_server.c"
    INCLUDE_DIRS    "include"
    REQUIRES        esp_http_server esp_wifi esp_netif nvs_flash
)