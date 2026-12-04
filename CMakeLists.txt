
cmake_minimum_required(VERSION 3.20)

project(GLITCHLAB_MIXED_MEDIA VERSION 0.1.0 LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "Windows build only")
endif()

set(OPENFX_SDK "${CMAKE_SOURCE_DIR}/openfx")

if(NOT EXISTS "${OPENFX_SDK}/include/ofxCore.h")
    message(FATAL_ERROR "OpenFX SDK headers not found")
endif()

add_library(GLITCHLAB_MIXED_MEDIA MODULE
    src/CollageEffect.cpp
)

target_include_directories(GLITCHLAB_MIXED_MEDIA PRIVATE
    "${OPENFX_SDK}/include"
)

target_compile_features(GLITCHLAB_MIXED_MEDIA PRIVATE cxx_std_17)

target_compile_definitions(GLITCHLAB_MIXED_MEDIA PRIVATE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
)

if(MSVC)
    target_compile_options(GLITCHLAB_MIXED_MEDIA PRIVATE /W4 /permissive-)
endif()

set_target_properties(GLITCHLAB_MIXED_MEDIA PROPERTIES
    PREFIX ""
    SUFFIX ".ofx"
    OUTPUT_NAME "GLITCHLAB_MIXED_MEDIA"
)

set(OFX_BUNDLE
    "${CMAKE_BINARY_DIR}/GLITCHLAB_MIXED_MEDIA.ofx.bundle/Contents/Win64"
)

add_custom_command(TARGET GLITCHLAB_MIXED_MEDIA POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${OFX_BUNDLE}"
    COMMAND ${CMAKE_COMMAND} -E copy
        "$<TARGET_FILE:GLITCHLAB_MIXED_MEDIA>"
        "${OFX_BUNDLE}/GLITCHLAB_MIXED_MEDIA.ofx"
    VERBATIM
)
