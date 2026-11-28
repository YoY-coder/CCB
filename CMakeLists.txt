cmake_minimum_required(VERSION 3.22)

# macOS : binaire universel (Intel + Apple Silicon), compatible macOS 10.13+.
# Doit etre fixe AVANT project().
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Architectures macOS")
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Version macOS minimale")

project(CCB VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

option(CCB_BUILD_TESTS "Construire l'executable de tests DSP" ON)
# VST3 partout, AU en plus sur macOS.
if(APPLE)
    set(CCB_FORMATS "VST3;AU" CACHE STRING "Formats a produire (VST3;AU;Standalone)")
else()
    set(CCB_FORMATS "VST3" CACHE STRING "Formats a produire (VST3;Standalone)")
endif()

# --- JUCE 8, fige a une version precise -------------------------------------
# Pour reutiliser un JUCE deja telecharge :
#   -DFETCHCONTENT_SOURCE_DIR_JUCE=/chemin/vers/JUCE
include(FetchContent)
set(FETCHCONTENT_QUIET OFF)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.15
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(JUCE)

# --- Briques communes a toute la suite CCB ----------------------------------
add_subdirectory(shared)

# --- Un dossier par plugin ---------------------------------------------------
add_subdirectory(plugins/CCBTape)
add_subdirectory(plugins/CCBDistortion)
add_subdirectory(plugins/CCBComp)
add_subdirectory(plugins/CCBNoise)
add_subdirectory(plugins/CCBCrush)

# --- Tests DSP ---------------------------------------------------------------
if(CCB_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
