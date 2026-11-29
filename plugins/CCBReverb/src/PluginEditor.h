#pragma once

#include "PluginProcessor.h"
#include "ui/CCBModuleLayout.h"

/** Interface de CCB Reverb : l'editeur commun de la suite CCB, qui affiche
    le panneau de module ccb::ReverbPanel (shared/ui/panels/).
    Le meme panneau pourra etre affiche tel quel dans CCB Rack. */
class CCBReverbEditor : public ccb::CCBModuleEditor
{
public:
    explicit CCBReverbEditor (CCBReverbProcessor&);
};
