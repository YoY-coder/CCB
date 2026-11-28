#pragma once

#include "PluginProcessor.h"
#include "ui/CCBModuleLayout.h"

/** Interface de CCB Filter : l'editeur commun de la suite CCB, qui affiche
    simplement le panneau de module ccb::FilterPanel (shared/ui/panels/).
    Le meme panneau pourra etre affiche tel quel dans CCB Rack. */
class CCBFilterEditor : public ccb::CCBModuleEditor
{
public:
    explicit CCBFilterEditor (CCBFilterProcessor&);
};
