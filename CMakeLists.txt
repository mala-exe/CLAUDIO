cmake_minimum_required(VERSION 3.22)
project(VocalAI VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

option(VOCALAI_BUILD_TOOLS "Build the offscreen screenshot / self-test tool" OFF)

include(FetchContent)
FetchContent_Declare(JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 8.0.4
  GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

# Fonts (SIL OFL 1.1) embedded in the plugin
juce_add_binary_data(VocalAIFonts SOURCES
  assets/fonts/InstrumentSans-Regular.ttf
  assets/fonts/InstrumentSans-SemiBold.ttf
  assets/fonts/PlexMono-Regular.ttf
  assets/fonts/PlexMono-Medium.ttf)

set(VOCALAI_SOURCES
  src/Params.cpp
  src/PluginProcessor.cpp
  src/PluginEditor.cpp)

juce_add_plugin(VocalAI
  COMPANY_NAME "VocalAI"
  PLUGIN_MANUFACTURER_CODE Vcal
  PLUGIN_CODE Vcai
  FORMATS VST3
  PRODUCT_NAME "VOCAL AI"
  VST3_CATEGORIES Fx
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  NEEDS_MIDI_OUTPUT FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(VocalAI PRIVATE ${VOCALAI_SOURCES})
target_include_directories(VocalAI PRIVATE src)
target_compile_definitions(VocalAI PUBLIC
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(VocalAI
  PRIVATE VocalAIFonts juce::juce_audio_utils
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

if(VOCALAI_BUILD_TOOLS)
  juce_add_console_app(VocalAIShot PRODUCT_NAME "VocalAIShot")
  target_sources(VocalAIShot PRIVATE ${VOCALAI_SOURCES} tools/shot/main.cpp)
  target_include_directories(VocalAIShot PRIVATE src)
  target_compile_definitions(VocalAIShot PRIVATE
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1
    VOCALAI_NO_PLUGIN_ENTRY=1)
  target_link_libraries(VocalAIShot PRIVATE VocalAIFonts juce::juce_audio_utils
    juce::juce_recommended_config_flags)
endif()
