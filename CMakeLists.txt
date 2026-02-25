cmake_minimum_required(VERSION 3.22)

project(CoopSplitIDE VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

set(ABLETON_LINK_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../link" CACHE PATH "Path to Ableton Link SDK")

if (DEFINED JUCE_PATH AND EXISTS "${JUCE_PATH}/CMakeLists.txt")
  message(STATUS "Using local JUCE at ${JUCE_PATH}")
  add_subdirectory("${JUCE_PATH}" "${CMAKE_BINARY_DIR}/juce-local")
elseif (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
  message(STATUS "Using vendored JUCE from ${CMAKE_CURRENT_SOURCE_DIR}/JUCE")
  add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/JUCE" "${CMAKE_BINARY_DIR}/juce-vendored")
else()
  FetchContent_Declare(
    juce
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
  )
  FetchContent_MakeAvailable(juce)
endif()

if (EXISTS "${ABLETON_LINK_PATH}/AbletonLinkConfig.cmake")
  include("${ABLETON_LINK_PATH}/AbletonLinkConfig.cmake")
endif()

juce_add_gui_app(CoopSplitIDE
  PRODUCT_NAME "Cooperative Split IDE"
  COMPANY_NAME "maetyu-d"
)

target_sources(CoopSplitIDE PRIVATE
  Source/Main.cpp
  Source/MainComponent.h
  Source/MainComponent.cpp
  Source/SN76489.h
  Source/SN76489.cpp
  Source/GoogleDocSyncClient.h
  Source/GoogleDocSyncClient.cpp
  ../Nuked-OPN2/ym3438.c
)

target_include_directories(CoopSplitIDE PRIVATE
  ../Nuked-OPN2
)

target_compile_definitions(CoopSplitIDE PRIVATE
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(CoopSplitIDE PRIVATE
  juce::juce_gui_extra
  juce::juce_events
  juce::juce_data_structures
  juce::juce_audio_utils
)

if (TARGET Ableton::Link)
  target_link_libraries(CoopSplitIDE PRIVATE Ableton::Link)
  target_compile_definitions(CoopSplitIDE PRIVATE COOP_HAS_ABLETON_LINK=1)
endif()

juce_generate_juce_header(CoopSplitIDE)
