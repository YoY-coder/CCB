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
        JUCE_MODAL_LOOPS_PERMITTED=1
        CCB_SNAP_PROCESSOR=${processorClass}
        CCB_SNAP_PREFIX="${filePrefix}")
    target_link_libraries(${target}
        PRIVATE
            ccb::dsp
            ccb::ui
            ccb::panels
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
    ${CMAKE_SOURCE_DIR}/plugins/CCBDistortion/src/PluginEditor.cpp)

ccb_add_snapshot(Noise CCBNoiseProcessor ccb_noise
    ${CMAKE_SOURCE_DIR}/plugins/CCBNoise/src/PluginProcessor.cpp
    ${CMAKE_SOURCE_DIR}/plugins/CCBNoise/src/PluginEditor.cpp)

ccb_add_snapshot(Comp CCBCompProcessor ccb_comp
    ${CMAKE_SOURCE_DIR}/plugins/CCBComp/src/PluginProcessor.cpp
    ${CMAKE_SOURCE_DIR}/plugins/CCBComp/src/PluginEditor.cpp)

# CCB Delay : captures des trois modes, tiroir ouvert, et verification de l'etat.
ccb_add_snapshot(Delay CCBDelayProcessor ccb_delay
    ${CMAKE_SOURCE_DIR}/plugins/CCBDelay/src/PluginProcessor.cpp
    ${CMAKE_SOURCE_DIR}/plugins/CCBDelay/src/PluginEditor.cpp
    ${CMAKE_SOURCE_DIR}/plugins/CCBDelay/src/EchoDisplay.cpp)
target_compile_definitions(CCBDelaySnapshot PRIVATE CCB_SNAP_DELAY=1)

# CCB Crush et CCB Filter ont leur propre outil de capture.
function(ccb_add_own_snapshot name source)
    set(target CCB${name}Snapshot)
    juce_add_console_app(${target} PRODUCT_NAME "CCB ${name} Snapshot")
    target_sources(${target} PRIVATE
        ${source}
        ${CMAKE_SOURCE_DIR}/plugins/CCB${name}/src/PluginProcessor.cpp
        ${CMAKE_SOURCE_DIR}/plugins/CCB${name}/src/PluginEditor.cpp)
    target_include_directories(${target} PRIVATE ${CMAKE_SOURCE_DIR}/plugins/CCB${name}/src)
    target_compile_definitions(${target} PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JucePlugin_Name="CCB ${name}"
        JucePlugin_VersionString="${PROJECT_VERSION}")
    target_link_libraries(${target}
        PRIVATE ccb::dsp ccb::ui ccb::util juce::juce_audio_utils ${ARGN}
        PUBLIC juce::juce_recommended_config_flags)
endfunction()

ccb_add_own_snapshot(Crush CrushSnapshot.cpp)
ccb_add_own_snapshot(Filter FilterSnapshot.cpp ccb::ui_filter)


# Test de rechargement d'etat (un executable par plugin, enregistre dans ctest).
function(ccb_add_state_test name processorClass filePrefix)
    set(target CCB${name}StateTest)
    juce_add_console_app(${target} PRODUCT_NAME "CCB ${name} State Test")
    target_sources(${target} PRIVATE StateTest.cpp ${ARGN})
    target_include_directories(${target} PRIVATE ${CMAKE_SOURCE_DIR}/plugins/CCB${name}/src)
    target_compile_definitions(${target} PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JucePlugin_Name="CCB ${name}"
        JucePlugin_VersionString="${PROJECT_VERSION}"
        CCB_STATE_PROCESSOR=${processorClass}
        CCB_STATE_PREFIX="${filePrefix}"
        CCB_STATES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/states")
    target_link_libraries(${target}
        PRIVATE ccb::dsp ccb::ui ccb::panels ccb::util juce::juce_audio_utils
        PUBLIC juce::juce_recommended_config_flags)
    add_test(NAME ${target} COMMAND ${target})
endfunction()

ccb_add_state_test(Tape CCBTapeProcessor ccb_tape
    ${CMAKE_SOURCE_DIR}/plugins/CCBTape/src/PluginProcessor.cpp
    ${CMAKE_SOURCE_DIR}/plugins/CCBTape/src/PluginEditor.cpp)
ccb_add_state_test(Distortion CCBDistortionProcessor ccb_distortion
    ${CMAKE_SOURCE_DIR}/plugins/CCBDistortion/src/PluginProcessor.cpp
    ${CMAKE_SOURCE_DIR}/plugins/CCBDistortion/src/PluginEditor.cpp)
ccb_add_state_test(Comp CCBCompProcessor ccb_comp
    ${CMAKE_SOURCE_DIR}/plugins/CCBComp/src/PluginProcessor.cpp
    ${CMAKE_SOURCE_DIR}/plugins/CCBComp/src/PluginEditor.cpp)
ccb_add_state_test(Noise CCBNoiseProcessor ccb_noise
    ${CMAKE_SOURCE_DIR}/plugins/CCBNoise/src/PluginProcessor.cpp
    ${CMAKE_SOURCE_DIR}/plugins/CCBNoise/src/PluginEditor.cpp)

# Ancien test de rechargement de CCB Comp (etat sauvegarde avant la refonte).
juce_add_console_app(CCBCompStateTestV0 PRODUCT_NAME "CCB Comp State Test V0")
target_sources(CCBCompStateTestV0 PRIVATE
    CompStateTest.cpp
    ${CMAKE_SOURCE_DIR}/plugins/CCBComp/src/PluginProcessor.cpp
    ${CMAKE_SOURCE_DIR}/plugins/CCBComp/src/PluginEditor.cpp)
target_include_directories(CCBCompStateTestV0 PRIVATE ${CMAKE_SOURCE_DIR}/plugins/CCBComp/src)
target_compile_definitions(CCBCompStateTestV0 PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JucePlugin_Name="CCB Comp"
    JucePlugin_VersionString="${PROJECT_VERSION}")
target_link_libraries(CCBCompStateTestV0
    PRIVATE ccb::dsp ccb::ui ccb::panels ccb::util juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags)
add_test(NAME CCBCompStateTestV0 COMMAND CCBCompStateTestV0)
