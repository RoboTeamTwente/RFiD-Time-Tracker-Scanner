cmake_minimum_required(VERSION 3.16)
set(ENV_FILE .env)
idf_component_register(SRCS "main.c"
                    INCLUDE_DIRS "."
                    REQUIRES config_manager networking esp_http_client JSONParser scanner ui_manager http_server healthcheck)

