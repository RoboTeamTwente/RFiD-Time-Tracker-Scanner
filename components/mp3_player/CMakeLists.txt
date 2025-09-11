cmake_minimum_required(VERSION 3.16)

idf_component_register(
    SRCS "mp3_player.c"
    INCLUDE_DIRS "include"
    REQUIRES driver log freertos
)