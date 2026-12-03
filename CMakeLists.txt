cmake_minimum_required(VERSION 3.22)
project(blessmini VERSION 1.0.0)

add_subdirectory(JUCE)

juce_add_plugin(blessmini
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    PLUGIN_MANUFACTURER_CODE Blss
    PLUGIN_CODE Bmn1
    FORMATS VST3
    PRODUCT_NAME "blessmini")

juce_generate_juce_header(blessmini)

target_sources(blessmini PRIVATE
    PluginProcessor.cpp
    PluginEditor.cpp)

target_link_libraries(blessmini PRIVATE
    juce::juce_audio_utils
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)