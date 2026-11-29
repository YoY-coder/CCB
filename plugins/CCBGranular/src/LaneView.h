#pragma once

#include "GranularWidgets.h"
#include "PluginProcessor.h"
#include <vector>

namespace ccbgran
{

/** Ecran d'une lane : forme d'onde, grains en lueurs neon, tete de lecture
    qu'on attrape a la souris. Un clic sur un ecran vide ouvre le choix de fichier. */
class LaneScreen : public juce::Component, public juce::SettableTooltipClient
{
public:
    LaneScreen (CCBGranularProcessor&, int lane);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;

    void addGrain (const ccb::granular::GranularEngine::GrainEvent&);
    void advance (float seconds);

    std::function<void()> onEmptyClick;
    bool dragHover = false;   // un fichier survole la lane

private:
    struct VisualGrain { float pos, age, dur, speed, amp, pan; int oct; };

    juce::Rectangle<float> waveArea() const;
    void setPositionFromX (float x);
    juce::String stateText() const;

    CCBGranularProcessor& proc;
    ccb::granular::GranularEngine& engine;
    int lane;
    juce::Colour colour, alt;
    juce::Image glow, glowAlt;
    std::vector<VisualGrain> grains;
    juce::RangedAudioParameter *position, *freeze, *scan, *key, *window, *shape;
    bool holding = false;
    float scrubFlash = 0.0f;
};

/** Une lane complete : en-tete (sample, accord, interrupteurs, volume),
    ecran, puis la rangee de potards (Lecture, Grain, Hauteur, Espace). */
class LaneView : public juce::Component, public juce::FileDragAndDropTarget
{
public:
    LaneView (CCBGranularProcessor&, int lane);

    void paint (juce::Graphics&) override;
    void resized() override;

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { screen.dragHover = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { screen.dragHover = false; repaint(); }
    void filesDropped (const juce::StringArray& files, int, int) override;

    void tick (float seconds);
    LaneScreen screen;

private:
    void chooseFile();
    void updateFileButton();

    CCBGranularProcessor& proc;
    int lane;
    juce::Colour colour;
    std::unique_ptr<juce::FileChooser> chooser;
    int shownVersion = -1;

    juce::TextButton fileButton, clearButton { juce::CharPointer_UTF8 ("\xc3\x97") };
    ParamNumber tuneSt, tuneCt;
    ccb::CCBToggle key, freeze, mute, solo;
    ParamTwoState cloud;
    ParamSlider volume;

    ParamKnob position, scan, spray, size, density, window, shape, pitch, random, octave, reverse, spread, pan;
    ccb::CCBToggle quant;

    struct Group { juce::String name; std::vector<juce::Component*> items; };
    std::vector<Group> groups;
    std::vector<juce::Rectangle<int>> groupLabels;
};

} // namespace ccbgran
