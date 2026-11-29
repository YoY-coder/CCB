#pragma once

#include "PluginProcessor.h"
#include "ui/CCBModuleLayout.h"

/** Interface de CCB Tape : l'editeur commun de la suite CCB, qui affiche
    simplement le panneau de module ccb::TapePanel (shared/ui/panels/).
    Le meme panneau pourra etre affiche tel quel dans CCB Rack. */
class CCBTapeEditor : public ccb::CCBModuleEditor
{
public:
    explicit CCBTapeEditor (CCBTapeProcessor&);
};
