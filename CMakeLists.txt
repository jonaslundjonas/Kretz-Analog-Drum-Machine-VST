cmake_minimum_required(VERSION 3.15)

set(CMAKE_OSX_DEPLOYMENT_TARGET "13.0" CACHE STRING "Deployment target for macOS" FORCE)

project(KretzDrumVST VERSION 0.0.1)

# Fetch JUCE
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        master
)
FetchContent_MakeAvailable(JUCE)

# Add the plugin
juce_add_plugin(KretzDrumVST
    COMPANY_NAME "Kretz Audio Systems"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD TRUE
    PLUGIN_MANUFACTURER_CODE Juce
    PLUGIN_CODE Krtz
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "Kretz analog drum machine"
    BUNDLE_ID "com.KretzAudioSystems.KretzAnalogDrumMachine"
)

target_sources(KretzDrumVST
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/DrumVoice.cpp
        Source/DrumVoice.h
        Source/Sequencer.cpp
        Source/Sequencer.h
)

target_compile_definitions(KretzDrumVST PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(KretzDrumVST
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
