# Executable de tests DSP (console, sans interface graphique).
juce_add_console_app(CCBTests PRODUCT_NAME "CCB Tests")

target_sources(CCBTests PRIVATE TapeTests.cpp FilterTests.cpp)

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

# Captures et test d'ouverture de CCB Filter
juce_add_console_app(CCBFilterSnapshot PRODUCT_NAME "CCB Filter Snapshot")
target_sources(CCBFilterSnapshot PRIVATE
    FilterSnapshot.cpp
    ${CMAKE_SOURCE_DIR}/plugins/CCBFilter/src/PluginProcessor.cpp
    ${CMAKE_SOURCE_DIR}/plugins/CCBFilter/src/PluginEditor.cpp)
target_include_directories(CCBFilterSnapshot PRIVATE ${CMAKE_SOURCE_DIR}/plugins/CCBFilter/src)
target_compile_definitions(CCBFilterSnapshot PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JucePlugin_Name="CCB Filter"
    JucePlugin_VersionString="${PROJECT_VERSION}")
target_link_libraries(CCBFilterSnapshot
    PRIVATE
        ccb::dsp
        ccb::ui
        ccb::ui_filter
        ccb::util
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags)
