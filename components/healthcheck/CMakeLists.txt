idf_component_register(
    SRCS            "healthcheck.c"
    INCLUDE_DIRS    "include"
    REQUIRES         log networking   
)