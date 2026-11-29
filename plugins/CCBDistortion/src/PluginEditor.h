#pragma once

#include "PluginProcessor.h"
#include "ui/CCBModuleLayout.h"

/** Interface de CCB Distortion : l'editeur commun de la suite CCB, qui affiche
    simplement le panneau de module ccb::DistortionPanel (shared/ui/panels/).
    Le meme panneau pourra etre affiche tel quel dans CCB Rack. */
class CCBDistortionEditor : public ccb::CCBModuleEditor
{
public:
    explicit CCBDistortionEditor (CCBDistortionProcessor&);
};
