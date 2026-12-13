cmake_minimum_required(VERSION 3.22.1)
project(vicephone LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/android_native_app_glue.c")
    set(NATIVE_APP_GLUE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
elseif(DEFINED CMAKE_ANDROID_NDK AND EXISTS "${CMAKE_ANDROID_NDK}/sources/android/native_app_glue/android_native_app_glue.c")
    set(NATIVE_APP_GLUE_DIR "${CMAKE_ANDROID_NDK}/sources/android/native_app_glue")
elseif(DEFINED ANDROID_NDK AND EXISTS "${ANDROID_NDK}/sources/android/native_app_glue/android_native_app_glue.c")
    set(NATIVE_APP_GLUE_DIR "${ANDROID_NDK}/sources/android/native_app_glue")
else()
    message(FATAL_ERROR "Could not locate android_native_app_glue.c")
endif()

add_library(native_app_glue STATIC ${NATIVE_APP_GLUE_DIR}/android_native_app_glue.c)
target_include_directories(native_app_glue PUBLIC ${NATIVE_APP_GLUE_DIR})

# Required so NativeActivity can find its entry point
set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -u ANativeActivity_onCreate")

file(GLOB GAME_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)

add_library(vicephone SHARED ${GAME_SOURCES})

target_link_libraries(vicephone
    native_app_glue
    EGL
    GLESv3
    android
    log
    m)