#pragma once

#include "PluginProcessor.h"
#include "ui/CCBModuleLayout.h"

/** Interface de CCB Noise : l'editeur commun de la suite CCB, qui affiche
    simplement le panneau de module ccb::NoisePanel (shared/ui/panels/).
    Le meme panneau pourra etre affiche tel quel dans CCB Rack. */
class CCBNoiseEditor : public ccb::CCBModuleEditor
{
public:
    explicit CCBNoiseEditor (CCBNoiseProcessor&);
};
