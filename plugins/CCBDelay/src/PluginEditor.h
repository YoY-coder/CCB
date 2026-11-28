#pragma once

#include "PluginProcessor.h"
#include "ui/CCBModuleLayout.h"

/** Interface de CCB Delay : l'editeur commun de la suite CCB, qui affiche
    simplement le panneau de module ccb::DelayPanel (shared/ui/panels/).
    Le meme panneau pourra etre affiche tel quel dans CCB Rack. */
class CCBDelayEditor : public ccb::CCBModuleEditor
{
public:
    explicit CCBDelayEditor (CCBDelayProcessor&);
};
