# Registers the user input/scanner component.
idf_component_register(
    SRCS            "scanner.c"
    INCLUDE_DIRS    "include"
    REQUIRES        driver log freertos rc522
)