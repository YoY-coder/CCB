# Executable de tests DSP (console, sans interface graphique).
juce_add_console_app(CCBTests PRODUCT_NAME "CCB Tests")

target_sources(CCBTests PRIVATE TapeTests.cpp NoiseTests.cpp)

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

# Outil de capture de l'interface (et test "s'ouvre, se rouvre, garde sa taille").
juce_add_console_app(CCBTapeSnapshot PRODUCT_NAME "CCB Tape Snapshot")
target_sources(CCBTapeSnapshot PRIVATE
    Snapshot.cpp
    ${CMAKE_SOURCE_DIR}/plugins/CCBTape/src/PluginProcessor.cpp
    ${CMAKE_SOURCE_DIR}/plugins/CCBTape/src/PluginEditor.cpp)
target_include_directories(CCBTapeSnapshot PRIVATE ${CMAKE_SOURCE_DIR}/plugins/CCBTape/src)
target_compile_definitions(CCBTapeSnapshot PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JucePlugin_Name="CCB Tape"
    JucePlugin_VersionString="${PROJECT_VERSION}")
target_link_libraries(CCBTapeSnapshot
    PRIVATE
        ccb::dsp
        ccb::ui
        ccb::util
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags)

# Meme outil pour CCB Noise.
juce_add_console_app(CCBNoiseSnapshot PRODUCT_NAME "CCB Noise Snapshot")
target_sources(CCBNoiseSnapshot PRIVATE
    NoiseSnapshot.cpp
    ${CMAKE_SOURCE_DIR}/plugins/CCBNoise/src/PluginProcessor.cpp
    ${CMAKE_SOURCE_DIR}/plugins/CCBNoise/src/PluginEditor.cpp)
target_include_directories(CCBNoiseSnapshot PRIVATE ${CMAKE_SOURCE_DIR}/plugins/CCBNoise/src)
target_compile_definitions(CCBNoiseSnapshot PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_MODAL_LOOPS_PERMITTED=1
    JucePlugin_Name="CCB Noise"
    JucePlugin_VersionString="${PROJECT_VERSION}")
target_link_libraries(CCBNoiseSnapshot
    PRIVATE
        ccb::dsp
        ccb::ui
        ccb::util
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags)
