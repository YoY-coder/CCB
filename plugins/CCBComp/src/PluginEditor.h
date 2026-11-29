#pragma once

#include "PluginProcessor.h"
#include "ui/CCBModuleLayout.h"

/** Interface de CCB Comp : l'editeur commun de la suite CCB, qui affiche
    simplement le panneau de module ccb::CompPanel (shared/ui/panels/).
    Le meme panneau pourra etre affiche tel quel dans CCB Rack. */
class CCBCompEditor : public ccb::CCBModuleEditor
{
public:
    explicit CCBCompEditor (CCBCompProcessor&);
};
