# Briques partagees de la suite CCB.
#
# Ce sont des bibliotheques "INTERFACE" : leurs sources sont compilees dans
# chaque cible qui les utilise (plugin, tests, futur CCB Rack). C'est la facon
# la plus simple de partager du code qui depend des modules JUCE.

# --- DSP : aucune dependance a l'interface graphique ------------------------
add_library(ccb_dsp INTERFACE)
add_library(ccb::dsp ALIAS ccb_dsp)
target_sources(ccb_dsp INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/dsp/TapeProcessor.cpp)
target_include_directories(ccb_dsp INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ccb_dsp INTERFACE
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
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/CCBLookAndFeel.cpp)
target_include_directories(ccb_ui INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ccb_ui INTERFACE
    juce::juce_gui_basics
    juce::juce_audio_processors)
