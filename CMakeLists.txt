cmake_minimum_required(VERSION 3.16)
project(qmmf-camera-list LANGUAGES CXX)

# Copyright 2026 Canonical Ltd.
# SPDX-License-Identifier: GPL-3.0-only

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# The QMMF headers live under two include roots: qmmf-sdk/ for the SDK itself
# and camera-metadata/ for <system/camera_metadata.h>, which the SDK includes.
find_path(QMMF_INCLUDE_DIR
  NAMES qmmf-sdk/qmmf_recorder.h
  HINTS ${QMMF_SDK_ROOT}/include /usr/include /usr/local/include
  DOC "Directory containing the qmmf-sdk/ headers")

find_path(CAMERA_METADATA_INCLUDE_DIR
  NAMES system/camera_metadata.h
  HINTS ${QMMF_SDK_ROOT}/include/camera-metadata
        /usr/include/camera-metadata /usr/local/include/camera-metadata
  DOC "Directory containing system/camera_metadata.h")

find_library(QMMF_LIBRARY
  NAMES qmmf_recorder_client
  HINTS ${QMMF_SDK_ROOT}/lib /usr/lib /usr/local/lib
  DOC "Path to libqmmf_recorder_client.so")

find_library(QMMF_METADATA_LIBRARY
  NAMES qmmf_camera_metadata
  HINTS ${QMMF_SDK_ROOT}/lib /usr/lib /usr/local/lib
  DOC "Path to libqmmf_camera_metadata.so")

if(NOT QMMF_INCLUDE_DIR OR NOT CAMERA_METADATA_INCLUDE_DIR OR NOT QMMF_LIBRARY
   OR NOT QMMF_METADATA_LIBRARY)
  message(FATAL_ERROR
    "Could not locate the QMMF SDK. Install libqmmf-dev, or pass "
    "-DQMMF_SDK_ROOT=/path/to/sdk.")
endif()

add_executable(qmmf-camera-list src/qmmf_camera_list.cpp)
target_include_directories(qmmf-camera-list PRIVATE
  ${QMMF_INCLUDE_DIR} ${CAMERA_METADATA_INCLUDE_DIR})
target_link_libraries(qmmf-camera-list PRIVATE ${QMMF_LIBRARY} ${QMMF_METADATA_LIBRARY})

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(qmmf-camera-list PRIVATE -Wall -Wextra)
endif()

install(TARGETS qmmf-camera-list RUNTIME DESTINATION bin)
