#pragma once

#include "PluginProcessor.h"
#include "ui/CCBModuleLayout.h"

/** Interface de CCB Crush : l'editeur commun de la suite CCB, qui affiche
    simplement le panneau de module ccb::CrushPanel (shared/ui/panels/).
    Le meme panneau pourra etre affiche tel quel dans CCB Rack. */
class CCBCrushEditor : public ccb::CCBModuleEditor
{
public:
    explicit CCBCrushEditor (CCBCrushProcessor&);
};
