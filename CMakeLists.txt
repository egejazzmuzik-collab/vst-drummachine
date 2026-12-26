
cmake_minimum_required(VERSION 3.22)

project(RESONIX_DRUM VERSION 0.1.0 LANGUAGES C CXX)

include(FetchContent)

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 9.0.7
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(JUCE)

if(APPLE)
    set(RESONIX_FORMATS VST3 AU Standalone)
else()
    set(RESONIX_FORMATS VST3 Standalone)
endif()

juce_add_plugin(RESONIX_DRUM
    COMPANY_NAME "RESONIX"
    BUNDLE_ID com.resonix.drum
    PLUGIN_MANUFACTURER_CODE Rsnx
    PLUGIN_CODE RDrm
    PRODUCT_NAME "RESONIX DRUM"
    DESCRIPTION "Hybrid drum machine"

    FORMATS ${RESONIX_FORMATS}

    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE

    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

juce_generate_juce_header(RESONIX_DRUM)

target_sources(RESONIX_DRUM
    PRIVATE
        PluginProcessor.cpp
        PluginProcessor.h
        PluginEditor.cpp
        PluginEditor.h
)

target_compile_features(RESONIX_DRUM PRIVATE cxx_std_17)

target_compile_definitions(RESONIX_DRUM
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(RESONIX_DRUM
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp

    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
