cmake_minimum_required(VERSION 3.22)
if(NOT DEFINED METAMODULE_SDK_DIR)
    set(METAMODULE_SDK_DIR "${CMAKE_CURRENT_LIST_DIR}/../metamodule-plugin-sdk")
endif()
include(${METAMODULE_SDK_DIR}/plugin.cmake)

project(NotTooOld VERSION 0.1.0 DESCRIPTION "Various Modules" LANGUAGES C CXX ASM)

add_library(NotTooOld STATIC)
target_sources(NotTooOld PRIVATE
    src/plugin.cpp
    src/MixMatrix8x4.cpp
    src/LfoFriends.cpp
    src/OctoLooper.cpp
)
target_include_directories(NotTooOld PRIVATE src)

create_plugin(
    SOURCE_LIB      NotTooOld
    PLUGIN_NAME     NotTooOld
    PLUGIN_JSON     ${CMAKE_CURRENT_LIST_DIR}/plugin.json
    SOURCE_ASSETS   ${CMAKE_CURRENT_LIST_DIR}/res
    DESTINATION     ${CMAKE_CURRENT_LIST_DIR}/build
)
