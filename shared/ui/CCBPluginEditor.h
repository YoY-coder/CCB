#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "CCBLookAndFeel.h"
#include "CCBModuleLayout.h"
#include <atomic>
#include <memory>

namespace ccb
{

/** Editeur commun a tous les plugins CCB : il ne fait qu'afficher le
    "panneau de module" (TapePanel, CompPanel...) et le mettre a l'echelle.

    - meme taille par defaut et meme ratio pour toute la suite ;
    - redimensionnable de 60 % a 200 %, mise a l'echelle proportionnelle ;
    - la taille est memorisee dans l'etat du plugin (uiWidth / uiHeight).
      Une taille sauvegardee par une ancienne version (autre ratio) est
      convertie : on garde la largeur, la hauteur suit le nouveau ratio. */
class CCBPluginEditor : public juce::AudioProcessorEditor
{
public:
    static constexpr int baseWidth  = CCBModuleLayout::baseWidth;
    static constexpr int baseHeight = CCBModuleLayout::baseHeight;
    static constexpr float minScale = 0.6f, maxScale = 2.0f;

    CCBPluginEditor (juce::AudioProcessor& p, std::unique_ptr<juce::Component> panelToShow,
                     std::atomic<int>& widthStore, std::atomic<int>& heightStore)
        : AudioProcessorEditor (p), panel (std::move (panelToShow)), storedW (widthStore), storedH (heightStore)
    {
        const int savedW = storedW.load();

        setLookAndFeel (&lnf);
        panel->setLookAndFeel (&lnf);
        addAndMakeVisible (*panel);
        panel->setBounds (0, 0, baseWidth, baseHeight);

        setResizable (true, true);
        setResizeLimits (juce::roundToInt (baseWidth * minScale), juce::roundToInt (baseHeight * minScale),
                         juce::roundToInt (baseWidth * maxScale), juce::roundToInt (baseHeight * maxScale));
        getConstrainer()->setFixedAspectRatio ((double) baseWidth / (double) baseHeight);
        ready = true;
        const int w = juce::jlimit (juce::roundToInt (baseWidth * minScale), juce::roundToInt (baseWidth * maxScale), savedW);
        setSize (w, juce::roundToInt ((float) w * (float) baseHeight / (float) baseWidth));
    }

    ~CCBPluginEditor() override
    {
        panel->setLookAndFeel (nullptr);
        setLookAndFeel (nullptr);
    }

    void paint (juce::Graphics& g) override { g.fillAll (colours::background); }

    void resized() override
    {
        const float scale = (float) getWidth() / (float) baseWidth;
        panel->setTransform (juce::AffineTransform::scale (scale));
        if (! ready) return;
        storedW = getWidth();
        storedH = getHeight();
    }

    juce::Component& getPanel() noexcept { return *panel; }

private:
    CCBLookAndFeel lnf;
    std::unique_ptr<juce::Component> panel;
    std::atomic<int>& storedW;
    std::atomic<int>& storedH;
    bool ready = false;
    juce::TooltipWindow tooltips { this, 500 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CCBPluginEditor)
};

} // namespace ccb
