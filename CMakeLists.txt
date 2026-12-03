cmake_minimum_required(VERSION 3.22)
project(VELVET VERSION 0.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
option(VELVET_SNAPSHOT_TOOL "Build the screenshot tool (Linux/CI only)" OFF)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_binary_data(VelvetAssets SOURCES
    Assets/fonts/Bitter-SemiBold.ttf
    Assets/fonts/DMSans-Medium.ttf
    Assets/fonts/DMSans-SemiBold.ttf)
set_target_properties(VelvetAssets PROPERTIES POSITION_INDEPENDENT_CODE ON)

juce_add_plugin(VELVET
    COMPANY_NAME "mala-exe"
    PLUGIN_MANUFACTURER_CODE Mlxe
    PLUGIN_CODE Vlvt
    FORMATS VST3
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    PRODUCT_NAME "VELVET")

target_sources(VELVET PRIVATE
    Source/Plugin/PluginProcessor.cpp
    Source/Plugin/PresetLibrary.cpp
    Source/Plugin/PluginEditor.cpp)
target_include_directories(VELVET PRIVATE Source)

target_compile_definitions(VELVET PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(VELVET PRIVATE
    VelvetAssets
    juce::juce_audio_utils
    juce::juce_audio_processors
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)

if(VELVET_SNAPSHOT_TOOL)
    juce_add_console_app(VelvetSnapshot PRODUCT_NAME "VelvetSnapshot")
    target_sources(VelvetSnapshot PRIVATE
        Tests/snapshot.cpp
        Source/Plugin/PluginProcessor.cpp
        Source/Plugin/PresetLibrary.cpp
        Source/Plugin/PluginEditor.cpp)
    target_include_directories(VelvetSnapshot PRIVATE Source)
    target_compile_definitions(VelvetSnapshot PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(VelvetSnapshot PRIVATE VelvetAssets juce::juce_audio_utils juce::juce_audio_processors
        PUBLIC juce::juce_recommended_config_flags)
endif()
