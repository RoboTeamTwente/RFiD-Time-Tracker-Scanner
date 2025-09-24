# Registers the user input/http_server component.
idf_component_register(
    SRCS            "http_server.c"
    INCLUDE_DIRS    "include" "${CMAKE_CURRENT_BINARY_DIR}"
    REQUIRES        esp_http_server esp_wifi esp_netif nvs_flash networking
)
# Path to the conversion script
set(HTML_TO_HEADER_SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/html_to_header.py")

# Input HTML file
set(HTML_FILE  "${CMAKE_CURRENT_SOURCE_DIR}/config_form.html")

# Output header file
set(HEADER_FILE "${CMAKE_CURRENT_BINARY_DIR}/config_form.h")

# Add a custom command to generate the header file from the HTML file.
# This command runs the Python script to perform the conversion.
add_custom_command(
    OUTPUT ${HEADER_FILE}
    # The command to execute
    COMMAND ${Python3_EXECUTABLE} ${HTML_TO_HEADER_SCRIPT} ${HTML_FILE} ${HEADER_FILE}
    # This command depends on the input HTML file and the script itself.
    # If either changes, the command will be re-run.
    DEPENDS ${HTML_FILE} ${HTML_TO_HEADER_SCRIPT}
    COMMENT "Converting ${HTML_FILE} to ${HEADER_FILE}"
)


# Add the header as a source so it triggers generation
target_sources(${COMPONENT_LIB} PRIVATE ${HEADER_FILE})

