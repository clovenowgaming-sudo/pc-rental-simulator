cmake_minimum_required(VERSION 3.22.1)
project(pcrentalsim)

add_library(native_app_glue STATIC
    ${ANDROID_NDK}/sources/android/native_app_glue/android_native_app_glue.c)

add_library(pcrentalsim SHARED
    main.cpp
    game.cpp
    model.cpp
    shader.cpp)

target_include_directories(pcrentalsim PRIVATE
    ${ANDROID_NDK}/sources/android/native_app_glue)

target_link_libraries(pcrentalsim
    native_app_glue
    android
    EGL
    GLESv2
    log
    m)

target_compile_options(pcrentalsim PRIVATE -Wall -Wno-unused-parameter)

# android_native_app_glue needs its entry point force-kept or the linker strips it
set_target_properties(pcrentalsim PROPERTIES LINK_FLAGS "-u ANativeActivity_onCreate")
