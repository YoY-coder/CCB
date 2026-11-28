#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "CCBModeIcons.h"

namespace ccb::glyphs
{

/** Pictogrammes de la suite CCB (traits fins, dessines, sans police ni image).
    Tous ont la signature d'un IconPainter : (Graphics&, zone, couleur). */

/** Vitesse de bande : bobine + nombre de chevrons (1 = 7.5 ips, 2 = 15, 3 = 30). */
IconPainter tapeSpeed (int chevrons);

/** Petite courbe de transfert : 0 Soft, 1 Tube, 2 Diode, 3 Fuzz, 4 Fold. */
IconPainter distortionMode (int mode);

/** Compresseurs : ampoule + cellule (Opto), puce (VCA), transistor (FET), 4 boutons (All Buttons). */
IconPainter compOpto();
IconPainter compVca();
IconPainter compFet();
IconPainter allButtons();

/** Types de bruit (ordre de NoiseType) : version fixe des icones animees. */
IconPainter noiseType (int type);

/** Flocon (Freeze). */
IconPainter snowflake();

} // namespace ccb::glyphs
