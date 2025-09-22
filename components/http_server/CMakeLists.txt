# Registers the user input/http_server component.
idf_component_register(
    SRCS            "http_server.c"
    INCLUDE_DIRS    "include" "${CMAKE_CURRENT_BINARY_DIR}"
    REQUIRES        esp_http_server esp_wifi esp_netif nvs_flash
)

# HTML file
set(HTML_FILE "${CMAKE_CURRENT_SOURCE_DIR}/config_form.html")
set(HEADER_FILE "${CMAKE_CURRENT_BINARY_DIR}/config_form.h")

# Add custom command to generate header
add_custom_command(
    OUTPUT ${HEADER_FILE}
    COMMAND ${CMAKE_COMMAND} -E echo "Generating config_form.h from HTML"
    COMMAND xxd -i -n config_form ${HTML_FILE} > ${HEADER_FILE}
    DEPENDS ${HTML_FILE}
    VERBATIM
)

# Add the header as a source so it triggers generation
target_sources(${COMPONENT_LIB} PRIVATE ${HEADER_FILE})

