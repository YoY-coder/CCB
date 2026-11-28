# Executable de tests DSP (console, sans interface graphique).
juce_add_console_app(CCBTests PRODUCT_NAME "CCB Tests")

target_sources(CCBTests PRIVATE TapeTests.cpp CompTests.cpp)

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

# Meme outil pour CCB Comp (captures des trois modeles).
juce_add_console_app(CCBCompSnapshot PRODUCT_NAME "CCB Comp Snapshot")
target_sources(CCBCompSnapshot PRIVATE
    CompSnapshot.cpp
    ${CMAKE_SOURCE_DIR}/plugins/CCBComp/src/PluginProcessor.cpp
    ${CMAKE_SOURCE_DIR}/plugins/CCBComp/src/PluginEditor.cpp)
target_include_directories(CCBCompSnapshot PRIVATE ${CMAKE_SOURCE_DIR}/plugins/CCBComp/src)
target_compile_definitions(CCBCompSnapshot PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JucePlugin_Name="CCB Comp"
    JucePlugin_VersionString="${PROJECT_VERSION}")
target_link_libraries(CCBCompSnapshot
    PRIVATE
        ccb::dsp
        ccb::ui
        ccb::util
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags)

# Rechargement d'un etat CCB Comp sauvegarde avant la refonte de l'interface.
juce_add_console_app(CCBCompStateTest PRODUCT_NAME "CCB Comp State Test")
target_sources(CCBCompStateTest PRIVATE
    CompStateTest.cpp
    ${CMAKE_SOURCE_DIR}/plugins/CCBComp/src/PluginProcessor.cpp
    ${CMAKE_SOURCE_DIR}/plugins/CCBComp/src/PluginEditor.cpp)
target_include_directories(CCBCompStateTest PRIVATE ${CMAKE_SOURCE_DIR}/plugins/CCBComp/src)
target_compile_definitions(CCBCompStateTest PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JucePlugin_Name="CCB Comp"
    JucePlugin_VersionString="${PROJECT_VERSION}")
target_link_libraries(CCBCompStateTest
    PRIVATE
        ccb::dsp
        ccb::ui
        ccb::util
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags)
add_test(NAME CCBCompStateTest COMMAND CCBCompStateTest)
