cmake_minimum_required(VERSION 3.22)

project(MultiPolyWaveEditor VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(MultiPolyWaveEditor
    COMPANY_NAME "VOG Studio"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    FORMATS Standalone VST3
    PRODUCT_NAME "MultiPoly Wave Editor"
    PLUGIN_MANUFACTURER_CODE "VogS"
    PLUGIN_CODE "MpWe"
)

juce_generate_juce_header(MultiPolyWaveEditor)

target_sources(MultiPolyWaveEditor PRIVATE
    Source/WavetableBuffer.h
    Source/PluginProcessor.h
    Source/PluginProcessor.cpp
    Source/PluginEditor.h
    Source/PluginEditor.cpp
)

target_compile_definitions(MultiPolyWaveEditor PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_HOST=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(MultiPolyWaveEditor PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_formats
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
