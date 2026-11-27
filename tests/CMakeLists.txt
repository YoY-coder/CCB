# Executable de tests DSP (console, sans interface graphique).
juce_add_console_app(CCBTests PRODUCT_NAME "CCB Tests")

target_sources(CCBTests PRIVATE TapeTests.cpp)

target_compile_definitions(CCBTests PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0)

target_link_libraries(CCBTests
    PRIVATE
        ccb::dsp
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

add_test(NAME CCBTests COMMAND CCBTests)
