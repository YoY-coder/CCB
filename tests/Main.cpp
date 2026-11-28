// Tests DSP de la suite CCB.
//
//   CCBTests                 lance tous les tests (code de retour 0 = tout passe)
//   CCBTests --render <dir>  ecrit des rendus WAV sec / traite pour l'ecoute
//   CCBTests --bench         mesure le cout CPU de CCB Noise

#include "TestCommon.h"

// CCB Noise (tests/NoiseTests.cpp) : compteur d'echecs propre, renvoye par runNoiseTests().
int runNoiseTests();
int renderNoise (const juce::File& dir);
int benchNoise();

// CCB Comp (tests/CompTests.cpp)
int runCompTests();
int renderComp (const juce::File& dir, const juce::AudioBuffer<float>& dry, double fs);

int main (int argc, char** argv)
{
    using namespace ccbtest;

    if (argc >= 2 && juce::String (argv[1]) == "--bench")
        return benchNoise();

    if (argc >= 3 && juce::String (argv[1]) == "--render")
    {
        const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]);
        dir.createDirectory();
        const double fs = 48000.0;
        const auto dry = makeCleanSynth (fs, 16.0);
        writeWav (dir.getChildFile ("00_sec.wav"), dry, fs);
        renderTape (dir, dry, fs);
        renderDistortion (dir, dry, fs);
        renderNoise (dir);
        renderComp (dir, dry, fs);
        return 0;
    }

    runTapeTests();
    std::printf ("\n");
    runDistortionTests();
    failures += runNoiseTests();
    failures += runCompTests();

    std::printf ("\n%s (%d echec%s)\n", failures == 0 ? "TOUT PASSE" : "DES TESTS ECHOUENT",
                 failures, failures > 1 ? "s" : "");
    return failures == 0 ? 0 : 1;
}
