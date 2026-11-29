#include "LaneView.h"

namespace ccbgran
{

using namespace ccb;
using namespace ccb::granular;
using juce::CharPointer_UTF8;

namespace
{
    juce::Image makeGlow (juce::Colour c)
    {
        constexpr int size = 96;
        juce::Image img (juce::Image::ARGB, size, size, true);
        juce::Graphics g (img);
        juce::ColourGradient grad (c.withAlpha (0.95f), size * 0.5f, size * 0.5f, c.withAlpha (0.0f), size * 0.5f, 0.0f, true);
        grad.addColour (0.3, c.withAlpha (0.42f));
        grad.addColour (0.6, c.withAlpha (0.1f));
        g.setGradientFill (grad);
        g.fillEllipse (0.0f, 0.0f, (float) size, (float) size);
        return img;
    }

    float paramValue (juce::RangedAudioParameter* p) { return p->convertFrom0to1 (p->getValue()); }

    constexpr float footH = 24.0f;
}

//==============================================================================
LaneScreen::LaneScreen (CCBGranularProcessor& p, int l)
    : proc (p), engine (p.getEngine()), lane (l),
      colour (palette::lane (l)), alt (palette::laneAlt (l)),
      glow (makeGlow (palette::lane (l))), glowAlt (makeGlow (palette::laneAlt (l)))
{
    auto& s = p.getState();
    position = s.getParameter (ids::lane (l, ids::position));
    freeze = s.getParameter (ids::lane (l, ids::freeze));
    scan = s.getParameter (ids::lane (l, ids::scan));
    key = s.getParameter (ids::lane (l, ids::key));
    window = s.getParameter (ids::lane (l, ids::window));
    shape = s.getParameter (ids::lane (l, ids::shape));
    grains.reserve (512);
    setTooltip (CharPointer_UTF8 ("Attrape la t\xc3\xaate de lecture et d\xc3\xa9place-la : les grains suivent la souris. "
                                  "Glisse un fichier audio sur la lane pour le charger."));
}

juce::Rectangle<float> LaneScreen::waveArea() const
{
    return getLocalBounds().toFloat().reduced (1.0f).withTrimmedBottom (footH);
}

void LaneScreen::addGrain (const GranularEngine::GrainEvent& e)
{
    if (grains.size() >= 400)
        grains.erase (grains.begin());
    grains.push_back ({ e.position, 0.0f, juce::jmax (0.05f, e.duration), e.speed, e.amp, e.pan, e.octave });
}

void LaneScreen::advance (float dt)
{
    for (auto& g : grains)
        g.age += dt;
    grains.erase (std::remove_if (grains.begin(), grains.end(), [] (const VisualGrain& g) { return g.age >= g.dur; }),
                  grains.end());
    scrubFlash = juce::jmax (0.0f, scrubFlash - dt);
    repaint();
}

juce::String LaneScreen::stateText() const
{
    if (holding)
        return CharPointer_UTF8 ("SCRUB \xc2\xb7 LES GRAINS SUIVENT LA SOURIS");
    if (paramValue (freeze) > 0.5f)
        return juce::String (CharPointer_UTF8 ("FREEZE \xc2\xb7 SCAN EN PAUSE"));
    if (std::abs (scanSpeed (paramValue (scan))) < 1.0e-6f)
        return CharPointer_UTF8 ("SCAN ARR\xc3\x8aT\xc3\x89");
    return paramValue (key) > 0.5f ? "SUIT LE CLAVIER"
                                   : CharPointer_UTF8 ("HAUTEUR FIXE \xc2\xb7 1 NUAGE");
}

void LaneScreen::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff06070a));
    g.fillRoundedRectangle (bounds, 6.0f);

    auto sample = engine.getBank().getShared (lane);
    const auto wave = waveArea();
    const float mid = wave.getCentreY(), amp = wave.getHeight() * 0.42f;

    // Brume de la couleur de la lane
    juce::ColourGradient fog (colour.withAlpha (0.06f), 0.0f, wave.getY(), colour.withAlpha (0.07f), 0.0f, wave.getBottom(), false);
    fog.addColour (0.5, colour.withAlpha (0.015f));
    g.setGradientFill (fog);
    g.fillRect (wave);

    const float head = engine.getPlayhead (lane);

    if (sample == nullptr)
    {
        g.setFont (CCBLookAndFeel::titleFont (17.0f));
        g.setColour (dragHover ? colour : colours::text.withAlpha (0.8f));
        const auto err = proc.getLoadError (lane);
        juce::String main = proc.isLoading (lane) ? juce::String (CharPointer_UTF8 ("CHARGEMENT\xe2\x80\xa6"))
                          : dragHover ? juce::String ("POSE LE SAMPLE ICI")
                                      : juce::String (CharPointer_UTF8 ("GLISSE UN SAMPLE OU UNE LOOP ICI"));
        g.drawText (main, wave.withTrimmedBottom (wave.getHeight() * 0.25f), juce::Justification::centred);
        g.setFont (CCBLookAndFeel::monoFont (14.0f));
        g.setColour (err.isNotEmpty() ? colours::ember : colours::dim);
        g.drawText (err.isNotEmpty() ? err : juce::String (CharPointer_UTF8 ("WAV \xc2\xb7 AIFF \xc2\xb7 FLAC \xc2\xb7 MP3  \xe2\x80\x94  ou clique pour choisir un fichier")),
                    wave.withTrimmedTop (wave.getHeight() * 0.45f), juce::Justification::centredTop);
    }
    else
    {
        // Forme d'onde : plus lumineuse pres de la tete de lecture
        const int cols = juce::jmax (1, (int) (wave.getWidth() / 2.0f));
        const auto& peaks = sample->peaks;
        const int np = (int) peaks.size() / 2;
        for (int i = 0; i < cols; ++i)
        {
            const float t = (float) i / (float) cols;
            const int a = (int) (t * np), b = juce::jmax (a + 1, (int) ((float) (i + 1) / (float) cols * np));
            float lo = 0.0f, hi = 0.0f;
            for (int k = a; k < juce::jmin (b, np); ++k)
            {
                lo = juce::jmin (lo, peaks[(size_t) k * 2]);
                hi = juce::jmax (hi, peaks[(size_t) k * 2 + 1]);
            }
            float d = std::abs (t - head);
            d = juce::jmin (d, 1.0f - d);
            const float near = std::exp (-d * d * 144.0f);
            g.setColour (colour.withAlpha (0.18f + 0.34f * near));
            const float x = wave.getX() + t * wave.getWidth();
            const float y1 = mid - juce::jmin (1.0f, hi * 1.4f) * amp, y2 = mid - juce::jmax (-1.0f, lo * 1.4f) * amp;
            g.fillRect (x, y1, juce::jmax (1.0f, wave.getWidth() / (float) cols - 0.6f), juce::jmax (1.0f, y2 - y1));
        }

        // Grains : lueurs (taille = duree, opacite = fenetre du grain)
        const int win = juce::roundToInt (paramValue (window));
        const float sh = paramValue (shape) * 0.01f;
        for (const auto& gr : grains)
        {
            const float t = gr.age / gr.dur;
            const float e = GranularEngine::windowValue (win, t, sh) * gr.amp;
            if (e < 0.02f)
                continue;
            float pos = gr.pos + gr.speed * gr.age;
            pos -= std::floor (pos);
            const float x = wave.getX() + pos * wave.getWidth();
            const float y = mid + gr.pan * wave.getHeight() * 0.3f;
            const float r = juce::jlimit (12.0f, 52.0f, gr.dur * 70.0f) * (gr.oct > 0 ? 0.7f : (gr.oct < 0 ? 1.35f : 1.0f));
            g.setOpacity (juce::jmin (1.0f, e));
            g.drawImage (gr.oct != 0 ? glowAlt : glow, juce::Rectangle<float> (x - r, y - r * 0.75f, r * 2.0f, r * 1.5f));
            g.setColour (colours::frost.withAlpha (juce::jmin (1.0f, 0.75f * e)));
            g.fillEllipse (x - 1.4f, y - 1.4f, 2.8f, 2.8f);
            if (gr.oct != 0)
            {
                g.setColour (colours::frost.withAlpha (0.45f * e));
                g.drawEllipse (x - r * 0.35f, y - r * 0.35f, r * 0.7f, r * 0.7f, 1.0f);
            }
        }
        g.setOpacity (1.0f);

        // Tete de lecture
        const bool frozen = paramValue (freeze) > 0.5f;
        const float px = wave.getX() + head * wave.getWidth();
        const auto hc = frozen ? colours::frost : colour;
        for (int k = 3; k >= 1; --k)
        {
            g.setColour (hc.withAlpha (0.08f * (holding ? 1.6f : 1.0f)));
            g.fillRect (px - (float) k * 2.0f, wave.getY(), (float) k * 4.0f, wave.getHeight());
        }
        g.setColour (hc);
        g.fillRect (px - 1.0f, wave.getY(), 2.0f, wave.getHeight());
        juce::Path tri;
        tri.addTriangle (px - 7.0f, wave.getY(), px + 7.0f, wave.getY(), px, wave.getY() + 9.0f);
        g.fillPath (tri);
        if (frozen)
        {
            g.setFont (CCBLookAndFeel::monoFont (12.0f));
            g.drawText ("FREEZE", juce::Rectangle<float> (px + 6.0f, wave.getY() + 10.0f, 80.0f, 14.0f), juce::Justification::centredLeft);
        }
    }

    // Pied d'ecran : etat a gauche, infos du sample a droite
    auto foot = bounds.withTop (bounds.getBottom() - footH).reduced (10.0f, 0.0f);
    g.setColour (colours::line.withAlpha (0.6f));
    g.fillRect (bounds.getX() + 1.0f, foot.getY(), bounds.getWidth() - 2.0f, 1.0f);
    g.setFont (CCBLookAndFeel::monoFont (12.5f));
    g.setColour (colour);
    g.drawText (stateText(), foot, juce::Justification::centredLeft);
    if (sample != nullptr)
    {
        g.setColour (colours::dim);
        const auto info = juce::String (sample->lengthSeconds(), 2) + " s  " + juce::String (CharPointer_UTF8 ("\xc2\xb7")) + "  "
                        + juce::String (sample->sampleRate / 1000.0, 1) + " kHz  " + juce::String (CharPointer_UTF8 ("\xc2\xb7")) + "  "
                        + juce::String (sample->audio.getNumChannels() > 1 ? CharPointer_UTF8 ("st\xc3\xa9r\xc3\xa9o") : CharPointer_UTF8 ("mono"));
        g.drawText (info, foot, juce::Justification::centredRight);
    }

    g.setColour (dragHover ? colour : colours::line);
    g.drawRoundedRectangle (bounds.reduced (0.5f), 6.0f, dragHover ? 2.0f : 1.0f);
}

void LaneScreen::setPositionFromX (float x)
{
    const auto wave = waveArea();
    const float t = juce::jlimit (0.0f, 1.0f, (x - wave.getX()) / wave.getWidth());
    float p = t - engine.getScanOffset (lane);   // tete = Position + decalage du Scan
    p -= std::floor (p);
    position->setValueNotifyingHost (position->convertTo0to1 (p * 100.0f));
}

void LaneScreen::mouseDown (const juce::MouseEvent& e)
{
    if (engine.getBank().getShared (lane) == nullptr)
    {
        if (onEmptyClick) onEmptyClick();
        return;
    }
    holding = true;
    engine.setPlayheadHeld (lane, true);
    position->beginChangeGesture();
    setPositionFromX (e.position.x);
}

void LaneScreen::mouseDrag (const juce::MouseEvent& e)
{
    if (holding)
        setPositionFromX (e.position.x);
}

void LaneScreen::mouseUp (const juce::MouseEvent&)
{
    if (! holding)
        return;
    holding = false;
    position->endChangeGesture();
    engine.setPlayheadHeld (lane, false);
}

void LaneScreen::mouseMove (const juce::MouseEvent&)
{
    setMouseCursor (engine.getBank().getShared (lane) == nullptr ? juce::MouseCursor::PointingHandCursor
                                                                 : juce::MouseCursor::LeftRightResizeCursor);
}

//==============================================================================
LaneView::LaneView (CCBGranularProcessor& p, int l)
    : screen (p, l), proc (p), lane (l), colour (palette::lane (l)),
      tuneSt (p.getState(), ids::lane (l, ids::tuneSt), "Accord",
              CharPointer_UTF8 ("Accord du sample en demi-tons, pour le remettre dans la bonne tonalit\xc3\xa9 (glisser, molette)."), colour,
              [] (float v) { const int s = juce::roundToInt (v); return (s > 0 ? "+" : "") + juce::String (s) + " st"; }),
      tuneCt (p.getState(), ids::lane (l, ids::tuneCt), "",
              CharPointer_UTF8 ("Accord fin du sample en centi\xc3\xa8mes."), colour,
              [] (float v) { const int s = juce::roundToInt (v); return (s > 0 ? "+" : "") + juce::String (s) + " ct"; }),
      key (p.getState(), ids::lane (l, ids::key), "Key",
           CharPointer_UTF8 ("Allum\xc3\xa9 : la note jou\xc3\xa9""e transpose les grains. \xc3\x89teint : hauteur fixe, un seul nuage tant qu'une touche est tenue."), colour),
      freeze (p.getState(), ids::lane (l, ids::freeze), "Freeze",
              CharPointer_UTF8 ("Fige la t\xc3\xaate de lecture sans toucher au r\xc3\xa9glage du Scan."), colour),
      mute (p.getState(), ids::lane (l, ids::mute), "M", "Mute", colour),
      solo (p.getState(), ids::lane (l, ids::solo), "S", "Solo", colour),
      cloud (p.getState(), ids::lane (l, ids::cloud), "Nuage", "Synchrone",
             CharPointer_UTF8 ("Nuage : grains \xc3\xa0 des instants al\xc3\xa9""atoires. Synchrone : grains r\xc3\xa9guliers (son plus tonal)."), colour),
      volume (p.getState(), ids::lane (l, ids::volume), "Vol", "Volume de la lane", colour, 34, 70),
      position (p.getState(), ids::lane (l, ids::position), "Position", CharPointer_UTF8 ("O\xc3\xb9 les grains sont pris dans le sample."), colour),
      scan (p.getState(), ids::lane (l, ids::scan), "Scan",
            CharPointer_UTF8 ("D\xc3\xa9""filement de la t\xc3\xaate. Midi : arr\xc3\xaat. Droite : \xc3\xa0 l'endroit, gauche : \xc3\xa0 l'envers (jusqu'\xc3\xa0 x4)."), colour, true),
      spray (p.getState(), ids::lane (l, ids::spray), "Spray", CharPointer_UTF8 ("Al\xc3\xa9""a sur la position de chaque grain."), colour),
      size (p.getState(), ids::lane (l, ids::size), "Taille", CharPointer_UTF8 ("Dur\xc3\xa9""e d'un grain."), colour),
      density (p.getState(), ids::lane (l, ids::density), CharPointer_UTF8 ("Densit\xc3\xa9"), "Grains par seconde.", colour),
      window (p.getState(), ids::lane (l, ids::window), CharPointer_UTF8 ("Fen\xc3\xaatre"), CharPointer_UTF8 ("Forme d'un grain : Hann, Gauss, Triangle, Trap\xc3\xa8ze, Percu."), colour),
      shape (p.getState(), ids::lane (l, ids::shape), "Forme",
             CharPointer_UTF8 ("D\xc3\xa9place le sommet du grain : \xc3\xa0 gauche attaque s\xc3\xa8""che, \xc3\xa0 droite attaque lente."), colour),
      pitch (p.getState(), ids::lane (l, ids::pitch), "Pitch", "Transposition des grains en demi-tons.", colour, true),
      random (p.getState(), ids::lane (l, ids::random), CharPointer_UTF8 ("Al\xc3\xa9""a"),
              CharPointer_UTF8 ("D\xc3\xa9""saccord al\xc3\xa9""atoire de chaque grain, en centi\xc3\xa8mes. Avec Q : arrondi sur la gamme."), colour),
      octave (p.getState(), ids::lane (l, ids::octave), "Octave",
              CharPointer_UTF8 ("Midi : rien. Gauche : chance qu'un grain sorte une octave plus bas. Droite : une octave plus haut."), colour, true),
      reverse (p.getState(), ids::lane (l, ids::reverse), "Reverse", CharPointer_UTF8 ("Probabilit\xc3\xa9 qu'un grain soit lu \xc3\xa0 l'envers."), colour),
      spread (p.getState(), ids::lane (l, ids::spread), "Spread", CharPointer_UTF8 ("Panoramique al\xc3\xa9""atoire de chaque grain."), colour),
      pan (p.getState(), ids::lane (l, ids::pan), "Pan", "Panoramique de la lane.", colour, true),
      quant (p.getState(), ids::lane (l, ids::quant), "Q",
             CharPointer_UTF8 ("Q : l'al\xc3\xa9""a tombe sur les notes de la gamme (choisie en haut)."), colour)
{
    for (auto* c : std::initializer_list<juce::Component*> { &screen, &fileButton, &clearButton, &tuneSt, &tuneCt, &key, &cloud,
                                                             &freeze, &volume, &mute, &solo })
        addAndMakeVisible (c);

    groups = {
        { "Lecture", { &position, &scan, &spray } },
        { "Grain", { &size, &density, &window, &shape } },
        { "Hauteur", { &pitch, &random, &quant, &octave, &reverse } },
        { "Espace", { &spread, &pan } },
    };
    for (auto& gr : groups)
        for (auto* c : gr.items)
            addAndMakeVisible (c);

    fileButton.setColour (juce::TextButton::buttonOnColourId, colour);
    fileButton.setTooltip ("Charger un sample ou une loop (WAV, AIFF, FLAC, MP3). On peut aussi glisser un fichier sur la lane.");
    fileButton.onClick = [this] { chooseFile(); };
    clearButton.setTooltip ("Vider la lane");
    clearButton.onClick = [this] { proc.clearSample (lane); };
    screen.onEmptyClick = [this] { chooseFile(); };
    updateFileButton();
}

void LaneView::updateFileButton()
{
    auto s = proc.getEngine().getBank().getShared (lane);
    fileButton.setButtonText (s != nullptr ? juce::String (CharPointer_UTF8 ("\xe2\x97\x87  ")) + s->name
                                           : juce::String (CharPointer_UTF8 ("+  Charger un sample")));
    clearButton.setVisible (s != nullptr);
}

void LaneView::chooseFile()
{
    chooser = std::make_unique<juce::FileChooser> ("Choisir un sample pour la lane " + juce::String (lane + 1),
                                                   juce::File(), supportedWildcard());
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this] (const juce::FileChooser& fc)
                          {
                              const auto f = fc.getResult();
                              if (f.existsAsFile())
                                  proc.loadSampleAsync (lane, f);
                          });
}

bool LaneView::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files)
        if (isSupportedFile (juce::File (f)))
            return true;
    return false;
}

void LaneView::filesDropped (const juce::StringArray& files, int, int)
{
    screen.dragHover = false;
    for (auto& f : files)
        if (isSupportedFile (juce::File (f)))
        {
            proc.loadSampleAsync (lane, juce::File (f));
            break;
        }
    repaint();
}

void LaneView::tick (float seconds)
{
    const int v = proc.getEngine().getBank().getVersion (lane);
    if (v != shownVersion)
    {
        shownVersion = v;
        updateFileButton();
        resized();
    }
    screen.advance (seconds);
}

void LaneView::paint (juce::Graphics& g)
{
    // Filet lumineux a gauche, nom de la lane
    g.setColour (colour.withAlpha (0.8f));
    g.fillRect (0.0f, 14.0f, 2.0f, (float) getHeight() - 28.0f);
    g.setColour (colour.withAlpha (0.18f));
    g.fillRect (0.0f, 14.0f, 6.0f, (float) getHeight() - 28.0f);

    g.setFont (CCBLookAndFeel::titleFont (17.0f));
    g.setColour (colour);
    g.drawText ("LANE " + juce::String (lane + 1), juce::Rectangle<int> (18, 8, 90, 28), juce::Justification::centredLeft);

    g.setFont (CCBLookAndFeel::titleFont (11.5f));
    g.setColour (colours::dim);
    for (size_t i = 0; i < groups.size() && i < groupLabels.size(); ++i)
        g.drawText (CCBLookAndFeel::upper (groups[i].name), groupLabels[i], juce::Justification::centredLeft);

    g.setColour (colours::panelEdge);
    g.fillRect (0, getHeight() - 1, getWidth(), 1);
}

void LaneView::resized()
{
    auto area = getLocalBounds().withTrimmedLeft (18).withTrimmedRight (14);

    // En-tete
    auto head = area.removeFromTop (44).withTrimmedTop (8).withTrimmedBottom (8);
    head.removeFromLeft (90);
    const int fileW = juce::jmin (300, juce::GlyphArrangement::getStringWidthInt (CCBLookAndFeel::titleFont (14.0f), fileButton.getButtonText()) + 34);
    fileButton.setBounds (head.removeFromLeft (fileW));
    head.removeFromLeft (4);
    if (clearButton.isVisible())
    {
        clearButton.setBounds (head.removeFromLeft (28));
        head.removeFromLeft (14);
    }
    else
        head.removeFromLeft (10);
    tuneSt.setBounds (head.removeFromLeft (142));
    head.removeFromLeft (4);
    tuneCt.setBounds (head.removeFromLeft (70));

    solo.setBounds (head.removeFromRight (30));
    head.removeFromRight (4);
    mute.setBounds (head.removeFromRight (30));
    head.removeFromRight (12);
    volume.setBounds (head.removeFromRight (200));
    head.removeFromRight (14);
    freeze.setBounds (head.removeFromRight (78));
    head.removeFromRight (6);
    cloud.setBounds (head.removeFromRight (104));
    head.removeFromRight (6);
    key.setBounds (head.removeFromRight (56));

    // Rangee de potards en bas, ecran au milieu
    auto knobs = area.removeFromBottom (112);
    area.removeFromBottom (6);
    screen.setBounds (area);

    groupLabels.clear();
    auto row = knobs.withTrimmedTop (4);
    constexpr int knobW = 66, gap = 26;
    for (auto& gr : groups)
    {
        int w = 0;
        for (auto* c : gr.items)
            w += c == &quant ? 30 : knobW;
        auto block = row.removeFromLeft (w);
        row.removeFromLeft (gap);
        groupLabels.push_back (block.removeFromTop (18));
        for (auto* c : gr.items)
        {
            if (c == &quant)
                c->setBounds (block.removeFromLeft (30).withSizeKeepingCentre (28, 24).translated (0, -14));
            else
                c->setBounds (block.removeFromLeft (knobW));
        }
    }
}

} // namespace ccbgran
