target_link_libraries(blessmini
    PRIVATE
        juce::juce_audio_utils
        juce::juce_video
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
