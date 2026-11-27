// Tests DSP de la suite CCB. Etape 1 : verifie seulement que la brique se construit.
#include "dsp/TapeProcessor.h"
#include <cstdio>

int main()
{
    ccb::TapeProcessor tape;
    tape.prepare (48000.0, 512);
    juce::AudioBuffer<float> buffer (2, 512);
    buffer.clear();
    tape.process (buffer);
    std::printf ("CCB Tests : squelette OK\n");
    return 0;
}
