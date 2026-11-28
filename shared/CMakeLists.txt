# Briques partagees de la suite CCB.
#
# Ce sont des bibliotheques "INTERFACE" : leurs sources sont compilees dans
# chaque cible qui les utilise (plugin, tests, futur CCB Rack). C'est la facon
# la plus simple de partager du code qui depend des modules JUCE.

# --- DSP : aucune dependance a l'interface graphique ------------------------
add_library(ccb_dsp INTERFACE)
add_library(ccb::dsp ALIAS ccb_dsp)
target_sources(ccb_dsp INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/dsp/TapeProcessor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/dsp/DistortionProcessor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/dsp/CompProcessor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/dsp/CompModels.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/dsp/NoiseProcessor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/dsp/noise/NoiseGenerators.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/dsp/CrushProcessor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/dsp/DelayProcessor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/dsp/FilterProcessor.cpp)
target_include_directories(ccb_dsp INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ccb_dsp INTERFACE
    ccb_util
    juce::juce_dsp
    juce::juce_audio_processors)

# --- Utilitaires (randomisation...) ------------------------------------------
add_library(ccb_util INTERFACE)
add_library(ccb::util ALIAS ccb_util)
target_include_directories(ccb_util INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ccb_util INTERFACE juce::juce_audio_processors)

# --- Interface graphique commune (DA CCB) -----------------------------------
add_library(ccb_ui INTERFACE)
add_library(ccb::ui ALIAS ccb_ui)
target_sources(ccb_ui INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/CCBLookAndFeel.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/CCBComponents.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/CCBTapeReels.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/CCBVuMeter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/CCBNoiseScope.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/CCBNoiseIcon.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/CCBCrushPad.cpp

    ${CMAKE_CURRENT_SOURCE_DIR}/ui/CCBValueReadout.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/CCBModeIcons.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/CCBKnobRow.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/CCBDrawer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/CCBInteractiveScreen.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/CCBModuleLayout.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/CCBGlyphs.cpp)
target_include_directories(ccb_ui INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ccb_ui INTERFACE
    ccb_util
    juce::juce_gui_basics
    juce::juce_audio_processors)

# Polices libres (SIL OFL) embarquees : meme rendu sur Windows et Mac.
juce_add_binary_data(ccb_ui_data
    NAMESPACE ccb_binary
    SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/ui/fonts/ChakraPetch-SemiBold.ttf
        ${CMAKE_CURRENT_SOURCE_DIR}/ui/fonts/ShareTechMono-Regular.ttf)
set_target_properties(ccb_ui_data PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(ccb_ui INTERFACE ccb_ui_data)

# --- Affichage de CCB Filter (courbe + analyseur) ---------------------------
# Separe de ccb_ui : il depend du DSP du filtre, inutile a CCB Tape.
add_library(ccb_ui_filter INTERFACE)
add_library(ccb::ui_filter ALIAS ccb_ui_filter)
target_sources(ccb_ui_filter INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/CCBFilterDisplay.cpp)
target_link_libraries(ccb_ui_filter INTERFACE ccb_ui ccb_dsp juce::juce_dsp)

# --- Panneaux de module (interface complete de chaque brique) ---------------
# Un panneau = gabarit commun + ecran interactif + potards + tiroir, relie aux
# parametres et aux mesures du module DSP. Utilise par chaque plugin, et plus
# tard tel quel par CCB Rack.
add_library(ccb_panels INTERFACE)
add_library(ccb::panels ALIAS ccb_panels)
target_sources(ccb_panels INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/panels/TapePanel.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/panels/DistortionPanel.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/panels/CompPanel.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/panels/NoisePanel.cpp)
target_include_directories(ccb_panels INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ccb_panels INTERFACE ccb_ui ccb_dsp)
