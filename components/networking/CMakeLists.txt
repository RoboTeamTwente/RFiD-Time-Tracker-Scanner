# Registers the networking component.
idf_component_register(
    SRCS            "networking.c"
    INCLUDE_DIRS    "include"
    REQUIRES        esp_wifi esp_event esp_netif nvs_flash esp_http_client log freertos  mbedtls
    )