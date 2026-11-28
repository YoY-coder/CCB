# Executable de tests DSP (console, sans interface graphique).
juce_add_console_app(CCBTests PRODUCT_NAME "CCB Tests")

target_sources(CCBTests PRIVATE
    Main.cpp
    TapeTests.cpp
    DistortionTests.cpp
    CompTests.cpp
    NoiseTests.cpp
    CrushTests.cpp
    DelayTests.cpp
    FilterTests.cpp)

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

# Outil de capture de l'interface (et test "s'ouvre, se rouvre, garde sa taille"),
# un executable par plugin : CCB<Nom>Snapshot.
function(ccb_add_snapshot name processorClass filePrefix)
    set(target CCB${name}Snapshot)
    juce_add_console_app(${target} PRODUCT_NAME "CCB ${name} Snapshot")
    target_sources(${target} PRIVATE
        Snapshot.cpp
        ${ARGN})
    target_include_directories(${target} PRIVATE ${CMAKE_SOURCE_DIR}/plugins/CCB${name}/src)
    target_compile_definitions(${target} PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JucePlugin_Name="CCB ${name}"
        JucePlugin_VersionString="${PROJECT_VERSION}"
        CCB_SNAP_PROCESSOR=${processorClass}
        CCB_SNAP_PREFIX="${filePrefix}")
    target_link_libraries(${target}
        PRIVATE
            ccb::dsp
            ccb::ui
            ccb::util
            juce::juce_audio_utils
        PUBLIC
            juce::juce_recommended_config_flags)
endfunction()

ccb_add_snapshot(Tape CCBTapeProcessor ccb_tape
    ${CMAKE_SOURCE_DIR}/plugins/CCBTape/src/PluginProcessor.cpp
    ${CMAKE_SOURCE_DIR}/plugins/CCBTape/src/PluginEditor.cpp)

ccb_add_snapshot(Distortion CCBDistortionProcessor ccb_distortion
    ${CMAKE_SOURCE_DIR}/plugins/CCBDistortion/src/PluginProcessor.cpp
    ${CMAKE_SOURCE_DIR}/plugins/CCBDistortion/src/PluginEditor.cpp
    ${CMAKE_SOURCE_DIR}/plugins/CCBDistortion/src/TransferCurveDisplay.cpp)

# CCB Comp a son propre outil de capture (un modele par capture, vu-metres animes).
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


# CCB Crush : captures avec signal (oscilloscope), tiroir ouvert, ecran degrade.
juce_add_console_app(CCBCrushSnapshot PRODUCT_NAME "CCB Crush Snapshot")
target_sources(CCBCrushSnapshot PRIVATE
    CrushSnapshot.cpp
    ${CMAKE_SOURCE_DIR}/plugins/CCBCrush/src/PluginProcessor.cpp
    ${CMAKE_SOURCE_DIR}/plugins/CCBCrush/src/PluginEditor.cpp)
target_include_directories(CCBCrushSnapshot PRIVATE ${CMAKE_SOURCE_DIR}/plugins/CCBCrush/src)
target_compile_definitions(CCBCrushSnapshot PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JucePlugin_Name="CCB Crush"
    JucePlugin_VersionString="${PROJECT_VERSION}")
target_link_libraries(CCBCrushSnapshot
    PRIVATE
        ccb::dsp
        ccb::ui
        ccb::util
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags)
# CCB Delay : captures des trois modes, tiroir ouvert, et verification de l'etat.
ccb_add_snapshot(Delay CCBDelayProcessor ccb_delay
    ${CMAKE_SOURCE_DIR}/plugins/CCBDelay/src/PluginProcessor.cpp
    ${CMAKE_SOURCE_DIR}/plugins/CCBDelay/src/PluginEditor.cpp
    ${CMAKE_SOURCE_DIR}/plugins/CCBDelay/src/EchoDisplay.cpp)
target_compile_definitions(CCBDelaySnapshot PRIVATE CCB_SNAP_DELAY=1)

# CCB Filter : captures et test d'ouverture.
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
