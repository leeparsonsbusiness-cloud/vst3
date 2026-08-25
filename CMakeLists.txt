cmake_minimum_required(VERSION 3.22)
project(DrumSynthesizer VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Add local JUCE 8 framework directory
add_subdirectory(JUCE)

juce_add_plugin(DrumSynthesizer
    COMPANY_NAME "AntigravityDSP"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    PLUGIN_MANUFACTURER_CODE Anti
    PLUGIN_CODE DrmS
    FORMATS VST3 Standalone
    PRODUCT_NAME "Drum Synthesizer"
)

target_sources(DrumSynthesizer
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/DSP/KickVoice.cpp
        Source/DSP/SubBoomVoice.cpp
        Source/DSP/SnareClapVoice.cpp
        Source/DSP/HatPercVoice.cpp
        Source/DSP/RiserVoice.cpp
        Source/DSP/MasterBusDSP.cpp
        Source/GUI/CustomLookandFeel.cpp
        Source/GUI/DrumPadComponent.cpp
        Source/GUI/WaveformEditorComponent.cpp
)

target_include_directories(DrumSynthesizer PRIVATE Source)

target_compile_definitions(DrumSynthesizer
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(DrumSynthesizer
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_dsp
        juce::juce_gui_extra
        juce::juce_gui_basics
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
