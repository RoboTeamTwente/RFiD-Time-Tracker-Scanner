# Registers the JSON parsing component.
idf_component_register(
    SRCS            "JSONParser.c"
    INCLUDE_DIRS    "include"
    REQUIRES         log json networking   
)