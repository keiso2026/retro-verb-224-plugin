cmake_minimum_required(VERSION 3.22)

# Minimum macOS version: 10.13 (High Sierra) on Intel.
# The arm64 (Apple Silicon) slice automatically gets 11.0 as its minimum.
# This must be set before project().
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")

project(RetroVerb224 VERSION 1.0.0)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.10
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(RetroVerb224
    COMPANY_NAME            "keiso"
    COMPANY_COPYRIGHT       "Copyright (c) 2026 keiso"
    BUNDLE_ID               "com.keiso.retroverb224"
    PLUGIN_MANUFACTURER_CODE Keis
    PLUGIN_CODE             RV24
    FORMATS                 VST3 AU Standalone
    PRODUCT_NAME            "Retro Verb 224"
    DESCRIPTION             "Digital reverb in the style of a classic 1978 hardware digital reverb (modulated tank, Hall / Plate / Room programs)"
    IS_SYNTH                FALSE
    NEEDS_MIDI_INPUT        FALSE
    NEEDS_MIDI_OUTPUT       FALSE
    IS_MIDI_EFFECT          FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES         Fx Reverb
    AU_MAIN_TYPE            kAudioUnitType_Effect
)

juce_generate_juce_header(RetroVerb224)

target_sources(RetroVerb224 PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)

target_compile_definitions(RetroVerb224 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(RetroVerb224
    PRIVATE juce::juce_audio_utils juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# Optional headless DSP test harness (not part of the shipped plugin build;
# the GitHub workflow does not enable it).
option(RETRO_VERB_224_BUILD_TESTS "Build the Retro Verb RM DSP test harness" OFF)
if(RETRO_VERB_224_BUILD_TESTS)
    juce_add_console_app(RetroVerb224Test PRODUCT_NAME "RetroVerb224Test" VERSION 1.0.0)
    juce_generate_juce_header(RetroVerb224Test)
    target_sources(RetroVerb224Test PRIVATE
        Test/TestMain.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_compile_definitions(RetroVerb224Test PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JucePlugin_Name="Retro Verb 224"
        JucePlugin_Desc="Digital reverb"
        JucePlugin_Manufacturer="keiso"
        JucePlugin_ManufacturerCode=0x4b656973
        JucePlugin_PluginCode=0x52563234
        JucePlugin_VersionString="1.0.0")
    target_link_libraries(RetroVerb224Test
        PRIVATE juce::juce_audio_utils juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endif()
