cmake_minimum_required(VERSION 3.22)

project(VOCALIZER VERSION 1.7.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# macOS: build one binary for both Apple Silicon and Intel Macs
if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "" FORCE)
endif()

# Windows: link the runtime statically so users don't need extra installers
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    add_compile_options(/utf-8)   # source files are UTF-8 (Czech texts)
endif()

# GitHub owner/repo whose (public) Releases the plugin checks for updates
set(VOCALIZER_UPDATE_REPO "musicbysilentone/vocalizer" CACHE STRING "GitHub owner/repo checked for updates")

# Use a local JUCE checkout if given (-DJUCE_DIR=...), otherwise download it.
if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)
endif()

set(VOCALIZER_FORMATS VST3)
if(VOCALIZER_STANDALONE)
    list(APPEND VOCALIZER_FORMATS Standalone)
endif()

juce_add_plugin(VOCALIZER
    COMPANY_NAME "silenTone"
    COMPANY_WEBSITE "https://github.com/musicbysilentone/vocalizer"
    PRODUCT_NAME "VOCALIZER"
    PLUGIN_MANUFACTURER_CODE Vclz
    PLUGIN_CODE Vcl1
    FORMATS ${VOCALIZER_FORMATS}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Fx Dynamics EQ
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(VOCALIZER PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Analyzer.cpp
    Source/Params.cpp)

target_compile_definitions(VOCALIZER PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    VOCALIZER_VERSION="${PROJECT_VERSION}"
    VOCALIZER_UPDATE_REPO="${VOCALIZER_UPDATE_REPO}")

target_link_libraries(VOCALIZER
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Offline tests (Linux/CI): cmake -DVOCALIZER_TESTS=ON
option(VOCALIZER_TESTS "Build the offline test harness" OFF)
if(VOCALIZER_TESTS)
    juce_add_console_app(VocalizerTests PRODUCT_NAME "VocalizerTests")
    target_sources(VocalizerTests PRIVATE
        test/TestMain.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/Analyzer.cpp
        Source/Params.cpp)
    target_compile_definitions(VocalizerTests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1 VOCALIZER_NO_UPDATE_CHECK=1 VOCALIZER_VERSION="${PROJECT_VERSION}")
    target_link_libraries(VocalizerTests PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_audio_formats
                          PUBLIC juce::juce_recommended_config_flags)
endif()
