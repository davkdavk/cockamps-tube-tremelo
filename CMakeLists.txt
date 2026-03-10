cmake_minimum_required(VERSION 3.22)
project(TubeTremolo VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)

# JUCE path
if(NOT DEFINED JUCE_PATH)
    set(JUCE_PATH "${CMAKE_SOURCE_DIR}/../JUCE")
endif()
add_subdirectory(${JUCE_PATH} JUCE EXCLUDE_FROM_ALL)

juce_add_plugin(TubeTremolo
    PLUGIN_MANUFACTURER_CODE Ystu
    PLUGIN_CODE             Ttvs
    FORMATS                 VST3
    PLUGIN_NAME             "CockAmps: Tube Tremelo"
    PRODUCT_NAME            "TubeTremolo"
    COMPANY_NAME            "Cockamps Audio"
    BUNDLE_ID               "com.cockamps.TubeTremolo"
    IS_SYNTH                FALSE
    NEEDS_MIDI_INPUT        FALSE
    NEEDS_MIDI_OUTPUT       FALSE
    IS_MIDI_EFFECT          FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

juce_generate_juce_header(TubeTremolo)

juce_add_binary_data(TubeTremoloData
    SOURCES TubeTremeloBG.png
)
set_target_properties(TubeTremoloData PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_sources(TubeTremolo PRIVATE
    Source/PluginEntry.cpp
    Source/TremEngine.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/TremEngine.h
    Source/PluginProcessor.h
    Source/PluginEditor.h
)

target_compile_definitions(TubeTremolo PUBLIC
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

if(UNIX AND NOT APPLE)
    target_compile_options(TubeTremolo PRIVATE -fvisibility=hidden)
endif()

if(WIN32)
    target_compile_definitions(TubeTremolo PUBLIC NOMINMAX)
endif()

target_link_libraries(TubeTremolo PRIVATE
    TubeTremoloData
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_gui_basics
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
