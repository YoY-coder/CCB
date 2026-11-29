#include "RackView.h"
#include "ui/panels/FilterPanel.h"
#include "ui/panels/DistortionPanel.h"
#include "ui/panels/TapePanel.h"
#include "ui/panels/CompPanel.h"
#include "ui/panels/CrushPanel.h"
#include "ui/panels/NoisePanel.h"
#include "ui/panels/DelayPanel.h"
#include "ui/panels/ReverbPanel.h"

namespace ccb
{

namespace
{
    namespace col = colours;
    juce::String fr (const char* t) { return juce::String::fromUTF8 (t); }

    constexpr int W = RackView::baseWidth, H = RackView::baseHeight;
    constexpr int margin = 16, consoleTop = 72, footerH = 28;
    constexpr int consoleH = H - consoleTop - footerH - 2;
    constexpr int narrowW = 104, chipW = 26, xyW = 120, gap = 6;
    constexpr int navH = 36;

    int wideWidth()
    {
        const int fixed = 3 * narrowW + 3 * chipW + xyW + 11 * gap;
        return (W - 2 * margin - fixed) / 5;
    }
}

//==============================================================================
RackPresetBar::RackPresetBar (RackController& c) : controller (c)
{
    for (auto* b : { &prev, &next, &save })
        addAndMakeVisible (b);
    prev.setTooltip (fr ("Preset précédent"));
    next.setTooltip (fr ("Preset suivant"));
    save.setTooltip (fr ("Sauvegarder les réglages actuels comme preset (réglages, ordre de la chaîne, cadenas)."));
    prev.onClick = [this] { step (-1); };
    next.onClick = [this] { step (+1); };
    save.onClick = [this] { showSaveDialog(); };
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

juce::Rectangle<int> RackPresetBar::nameBox() const
{
    return getLocalBounds().withTrimmedLeft (64).withTrimmedRight (70);
}

void RackPresetBar::resized()
{
    auto r = getLocalBounds();
    prev.setBounds (r.removeFromLeft (30).reduced (0, 6));
    r.removeFromLeft (4);
    next.setBounds (r.removeFromLeft (30).reduced (0, 6));
    save.setBounds (r.removeFromRight (62).reduced (0, 6));
}

void RackPresetBar::paint (juce::Graphics& g)
{
    auto box = nameBox().toFloat().reduced (4.0f, 4.0f);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (box, 4.0f);
    g.setColour (isMouseOver() ? col::text.withAlpha (0.5f) : col::panelEdge);
    g.drawRoundedRectangle (box, 4.0f, 1.0f);
    auto t = box.reduced (10.0f, 0.0f);
    const auto cat = controller.getCurrentPresetCategory();
    if (cat.isNotEmpty())
    {
        g.setColour (col::dim);
        g.setFont (CCBLookAndFeel::monoFont (12.0f));
        g.drawText (cat.toUpperCase(), t.removeFromLeft (84.0f), juce::Justification::centredLeft);
    }
    g.setColour (col::text);
    g.setFont (CCBLookAndFeel::titleFont (16.0f));
    g.drawText (controller.getCurrentPresetName() + fr ("  ▾"), t, juce::Justification::centredLeft);
}

void RackPresetBar::mouseUp (const juce::MouseEvent& e)
{
    if (nameBox().contains (e.getPosition()))
        showMenu();
}

std::vector<RackPreset> RackPresetBar::allPresets() const
{
    std::vector<RackPreset> list;
    list.push_back (RackController::initPreset());
    for (const auto& p : RackController::factoryPresets()) list.push_back (p);
    for (const auto& p : controller.loadUserPresets()) list.push_back (p);
    return list;
}

void RackPresetBar::step (int delta)
{
    const auto list = allPresets();
    int idx = 0;
    for (int i = 0; i < (int) list.size(); ++i)
        if (list[(size_t) i].name == controller.getCurrentPresetName() && list[(size_t) i].category == controller.getCurrentPresetCategory())
            idx = i;
    idx = (idx + delta + (int) list.size()) % (int) list.size();
    controller.applyPreset (list[(size_t) idx]);
    repaint();
}

void RackPresetBar::showMenu()
{
    juce::PopupMenu menu;
    menu.addItem (1, "Init", true, controller.getCurrentPresetName() == "Init");
    const auto& factory = RackController::factoryPresets();
    for (const auto& cat : RackController::categories())
    {
        juce::PopupMenu sub;
        for (int i = 0; i < (int) factory.size(); ++i)
            if (factory[(size_t) i].category == cat)
                sub.addItem (100 + i, factory[(size_t) i].name, true, factory[(size_t) i].name == controller.getCurrentPresetName());
        menu.addSubMenu (cat, sub);
    }
    const auto user = controller.loadUserPresets();
    juce::PopupMenu userMenu;
    for (int i = 0; i < (int) user.size(); ++i)
        userMenu.addItem (1000 + i, user[(size_t) i].category + " / " + user[(size_t) i].name);
    menu.addSubMenu ("User", userMenu, ! user.empty());
    menu.addSeparator();
    menu.addItem (2, fr ("Sauvegarder..."));
    menu.addItem (3, fr ("Ouvrir le dossier des presets"));

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [this, factory, user] (int r)
    {
        if (r == 1)                                     controller.applyPreset (RackController::initPreset());
        else if (r == 2)                                showSaveDialog();
        else if (r == 3)                                { RackController::userPresetFolder().createDirectory(); RackController::userPresetFolder().startAsProcess(); }
        else if (r >= 100 && r < 100 + (int) factory.size()) controller.applyPreset (factory[(size_t) (r - 100)]);
        else if (r >= 1000 && r < 1000 + (int) user.size())  controller.applyPreset (user[(size_t) (r - 1000)]);
        repaint();
    });
}

void RackPresetBar::showSaveDialog()
{
    auto* w = new juce::AlertWindow (fr ("Sauvegarder le preset"), fr ("Nom et catégorie du preset :"), juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor ("name", controller.getCurrentPresetName() == "Init" ? juce::String() : controller.getCurrentPresetName(), "Nom");
    auto cats = RackController::categories();
    cats.add ("User");
    w->addComboBox ("cat", cats, fr ("Catégorie"));
    if (auto* cb = w->getComboBoxComponent ("cat"))
        cb->setSelectedItemIndex (juce::jmax (0, cats.indexOf (controller.getCurrentPresetCategory())), juce::dontSendNotification);
    w->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Annuler", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    w->enterModalState (true, juce::ModalCallbackFunction::create ([this, w] (int result)
    {
        if (result == 1)
        {
            const auto name = w->getTextEditorContents ("name");
            const auto cat = w->getComboBoxComponent ("cat") != nullptr ? w->getComboBoxComponent ("cat")->getText() : juce::String ("User");
            controller.saveUserPreset (name, cat);
        }
        repaint();
    }), true);
}

//==============================================================================
RackView::RackView (RackUiContext& c)
    : ctx (c),
      presets (c.controller),
      rndAmount (c.state, RackEngine::IDs::rndAmount, "Amount",
                 fr ("Ampleur du RND global : faible = petites variations et peu d'échanges de place, 100 % = tout est retiré."),
                 col::magenta, false, CCBKnob::Style::linear),
      input  (c.state, RackEngine::IDs::input,  "Input",  fr ("Gain d'entrée du rack (pousse toute la chaîne)."), col::cyan, true),
      output (c.state, RackEngine::IDs::output, "Output", fr ("Gain de sortie du rack."), col::cyan, true),
      mix    (c.state, RackEngine::IDs::mix,    "Mix",    fr ("Mix général sec / traité (le sec est aligné sur la latence)."), col::cyan),
      bypass (c.state, RackEngine::IDs::bypass, "BYPASS", fr ("Contourne tout le rack, sans clic."), col::magenta),
      xyColumn (c)
{
    setSize (W, H);
    for (auto* comp : std::initializer_list<juce::Component*> { &presets, &rnd, &rndAmount, &input, &output, &mix, &bypass, &console })
        addAndMakeVisible (comp);
    addChildComponent (nav);
    addChildComponent (detailHolder);

    rnd.setColour (juce::TextButton::buttonOnColourId, col::magenta);
    rnd.setTooltip (fr ("RND global : nouveaux réglages et nouvel ordre pour les modules sans cadenas. "
                        "Ne touche jamais aux EQ, au Multiband, au pad XY ni aux ON / OFF."));
    rnd.onClick = [this]
    {
        const float a = ctx.state.getRawParameterValue (RackEngine::IDs::rndAmount)->load() * 0.01f;
        ctx.controller.randomize (a, rng);
    };

    for (int i = 0; i < numRackModules; ++i)
    {
        strips[(size_t) i] = std::make_unique<RackStrip> ((RackSlot) i, ctx);
        auto& s = *strips[(size_t) i];
        s.onOpen = [this] (RackSlot sl) { openDetail (sl); };
        s.drag = { [this] (RackSlot sl, const juce::MouseEvent& e) { startDrag (sl, e); },
                   [this] (RackSlot sl, const juce::MouseEvent& e) { moveDrag (sl, e); },
                   [this] (RackSlot sl, const juce::MouseEvent& e) { endDrag (sl, e); } };
        console.addAndMakeVisible (s);
    }
    const RackSlot utils[3] = { RackSlot::eq1, RackSlot::eq2, RackSlot::multiband };
    for (int i = 0; i < 3; ++i)
    {
        chips[(size_t) i] = std::make_unique<RackInsertChip> (utils[i], ctx);
        auto& ch = *chips[(size_t) i];
        ch.onClick = [this] (RackSlot sl) { toggleUtility (sl); };
        ch.drag = { [this] (RackSlot sl, const juce::MouseEvent& e) { startDrag (sl, e); },
                    [this] (RackSlot sl, const juce::MouseEvent& e) { moveDrag (sl, e); },
                    [this] (RackSlot sl, const juce::MouseEvent& e) { endDrag (sl, e); } };
        console.addAndMakeVisible (ch);
    }
    console.addAndMakeVisible (xyColumn);
    xyColumn.onExpand = [this] { setXyExpanded (xyOverlay == nullptr); };

    ctx.controller.onChange = [this] { triggerAsyncUpdate(); };
    resized();
    step();
    startTimerHz (30);
}

RackView::~RackView()
{
    stopTimer();
    ctx.controller.onChange = nullptr;
    cancelPendingUpdate();
}

void RackView::handleAsyncUpdate()
{
    if (draggingSlot == RackSlot::count)
        layoutConsole (false);
    presets.refresh();
    for (auto& s : strips) s->repaint();
    if (detailPanel != nullptr) nav.repaint();
}

//==============================================================================
int RackView::itemWidth (RackSlot s) const
{
    if (! isModule (s)) return chipW;
    return RackStrip::isWide (s) ? wideWidth() : narrowW;
}

juce::Component* RackView::itemFor (RackSlot s) const
{
    if (isModule (s)) return strips[(size_t) s].get();
    if (s == RackSlot::eq1) return chips[0].get();
    if (s == RackSlot::eq2) return chips[1].get();
    if (s == RackSlot::multiband) return chips[2].get();
    return nullptr;
}

RackStrip* RackView::getStrip (RackSlot s) const
{
    return isModule (s) ? strips[(size_t) s].get() : nullptr;
}

void RackView::layoutConsole (bool)
{
    int x = 0;
    for (auto s : ctx.controller.getOrder())
    {
        const int w = itemWidth (s);
        if (auto* c = itemFor (s))
            c->setBounds (x, 0, w, consoleH);
        x += w + gap;
    }
    xyColumn.setBounds (x, 0, xyW, consoleH);
    positionPopup();
}

void RackView::resized()
{
    presets.setBounds (224, 12, 430, 44);
    rnd.setBounds (676, 20, 64, 28);
    rndAmount.setBounds (748, 10, 130, 46);
    input.setBounds (900, 4, 72, 60);
    output.setBounds (976, 4, 72, 60);
    mix.setBounds (1052, 4, 72, 60);
    bypass.setBounds (1140, 20, 96, 28);
    console.setBounds (margin, consoleTop, W - 2 * margin, consoleH);
    nav.setBounds (margin, consoleTop, W - 2 * margin, navH);
    detailHolder.setBounds (margin, consoleTop + navH + 6, W - 2 * margin, consoleH - navH - 6);
    if (detailPanel != nullptr)
    {
        const float sc = juce::jmin ((float) detailHolder.getWidth() / (float) CCBModuleLayout::baseWidth,
                                     (float) detailHolder.getHeight() / (float) CCBModuleLayout::baseHeight);
        detailPanel->setTransform (juce::AffineTransform::scale (sc).translated (
            ((float) detailHolder.getWidth() - sc * (float) CCBModuleLayout::baseWidth) * 0.5f, 0.0f));
    }
    layoutConsole (false);
    if (xyOverlay != nullptr)
        xyOverlay->setCentrePosition (console.getBounds().getCentre());
}

void RackView::paint (juce::Graphics& g)
{
    using L = CCBLookAndFeel;
    L::drawBackground (g, getLocalBounds().toFloat());
    g.setFont (L::titleFont (30.0f));
    g.setColour (col::magenta);
    g.drawText ("CCB", juce::Rectangle<float> (20.0f, 12.0f, 80.0f, 40.0f), juce::Justification::centredLeft);
    g.setColour (col::text);
    g.drawText ("// RACK", juce::Rectangle<float> (88.0f, 12.0f, 130.0f, 40.0f), juce::Justification::centredLeft);

    // Niveaux d'entree / sortie du rack
    auto meters = juce::Rectangle<float> (1252.0f, 18.0f, 128.0f, 32.0f);
    const float lv[2] = { ctx.engine.getInputLevel(), ctx.engine.getOutputLevel() };
    const char* names[2] = { "IN", "OUT" };
    for (int i = 0; i < 2; ++i)
    {
        auto row = meters.removeFromTop (16.0f).reduced (0.0f, 3.0f);
        g.setColour (col::dim);
        g.setFont (L::monoFont (11.0f));
        g.drawText (names[i], row.removeFromLeft (28.0f), juce::Justification::centredLeft);
        g.setColour (col::line);
        g.fillRoundedRectangle (row, 2.0f);
        const float u = juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (lv[i], -60.0f) + 60.0f) / 60.0f);
        g.setColour (lv[i] > 0.99f ? col::magenta : col::cyan);
        g.fillRoundedRectangle (row.withWidth (row.getWidth() * u), 2.0f);
    }

    g.setColour (col::dim);
    g.setFont (L::monoFont (13.0f));
    g.drawText (footer, juce::Rectangle<float> (20.0f, (float) H - 24.0f, (float) W - 40.0f, 20.0f), juce::Justification::centredLeft);
}

void RackView::paintOverChildren (juce::Graphics& g)
{
    if (insertMarkerX < 0) return;
    const auto a = rackAccent (draggingSlot);
    juce::Path line;
    line.startNewSubPath ((float) insertMarkerX, (float) consoleTop + 4.0f);
    line.lineTo ((float) insertMarkerX, (float) (consoleTop + consoleH) - 4.0f);
    CCBLookAndFeel::strokeGlow (g, line, a, 2.0f, 1.0f);
}

//==============================================================================
// Glisser-deposer
int RackView::insertionIndexFor (int x, RackSlot dragged) const
{
    int idx = 0;
    for (auto s : ctx.controller.getOrder())
    {
        if (s == dragged) continue;
        if (auto* c = itemFor (s))
            if (c->getBounds().getCentreX() < x) ++idx;
    }
    return idx;
}

void RackView::startDrag (RackSlot s, const juce::MouseEvent& e)
{
    if (isModule (s) && ctx.controller.isLocked (s))
    {
        draggingSlot = RackSlot::count;
        return;
    }
    draggingSlot = s;
    if (auto* c = itemFor (s))
        dragOffsetX = e.getEventRelativeTo (c).getMouseDownX();
    if (popup != nullptr) { popup = nullptr; for (auto& ch : chips) ch->open = false; }
}

void RackView::moveDrag (RackSlot s, const juce::MouseEvent& e)
{
    if (s != draggingSlot) return;
    auto* c = itemFor (s);
    if (c == nullptr) return;
    const int x = e.getEventRelativeTo (&console).x;
    c->setTopLeftPosition (juce::jlimit (-20, console.getWidth() - c->getWidth() + 20, x - dragOffsetX), 0);
    // Marqueur d'insertion : entre les deux elements voisins
    const int idx = insertionIndexFor (c->getBounds().getCentreX(), s);
    int k = 0, mx = 0;
    for (auto o : ctx.controller.getOrder())
    {
        if (o == s) continue;
        if (k == idx) { if (auto* oc = itemFor (o)) mx = oc->getX() - gap / 2; break; }
        if (auto* oc = itemFor (o)) mx = oc->getRight() + gap / 2;
        ++k;
    }
    insertMarkerX = console.getX() + mx;
    repaint();
}

void RackView::endDrag (RackSlot s, const juce::MouseEvent&)
{
    if (s != draggingSlot) { layoutConsole (false); return; }
    auto* c = itemFor (s);
    const int idx = c != nullptr ? insertionIndexFor (c->getBounds().getCentreX(), s) : 0;
    draggingSlot = RackSlot::count;
    insertMarkerX = -1;
    ctx.controller.moveSlot (s, idx);
    layoutConsole (false);
    repaint();
}

//==============================================================================
// Utilitaires deplies
void RackView::toggleUtility (RackSlot s)
{
    const bool same = popup != nullptr && popup->getSlot() == s;
    popup = nullptr;
    for (auto& ch : chips) { ch->open = false; ch->repaint(); }
    if (same) return;
    if (s == RackSlot::multiband) popup = std::make_unique<RackMultibandPanel> (ctx);
    else                          popup = std::make_unique<RackEqPanel> (s, ctx);
    // Le bouton qui appelle est dans le panneau : on le detruit apres le clic.
    // (SafePointer cree ici, hors des lambdas : MSVC refuse "this" dans une capture imbriquee.)
    const juce::Component::SafePointer<RackView> self (this);
    popup->onClose = [self, s]
    {
        juce::MessageManager::callAsync ([sp = self, s]
        {
            if (sp != nullptr && sp->popup != nullptr && sp->popup->getSlot() == s) sp->toggleUtility (s);
        });
    };
    addAndMakeVisible (*popup);
    for (auto& ch : chips) if (ch->getSlot() == s) { ch->open = true; ch->repaint(); }
    positionPopup();
}

void RackView::positionPopup()
{
    if (popup == nullptr) return;
    auto* chip = itemFor (popup->getSlot());
    const int cx = chip != nullptr ? console.getX() + chip->getBounds().getCentreX() : W / 2;
    const int x = juce::jlimit (margin, W - margin - popup->getWidth(), cx - popup->getWidth() / 2);
    popup->setTopLeftPosition (x, consoleTop + 60);
}

void RackView::setXyExpanded (bool expanded)
{
    if (! expanded) { xyOverlay = nullptr; return; }
    xyOverlay = std::make_unique<RackXyOverlay> (ctx);
    const juce::Component::SafePointer<RackView> self (this);
    xyOverlay->onClose = [self] { juce::MessageManager::callAsync ([sp = self] { if (sp != nullptr) sp->setXyExpanded (false); }); };
    addAndMakeVisible (*xyOverlay);
    xyOverlay->setCentrePosition (console.getBounds().getCentre());
}

//==============================================================================
// Vue detaillee
std::unique_ptr<CCBModuleLayout> RackView::createPanel (RackSlot s)
{
    const auto& info = rackSlotInfo (s);
    juce::String outputID;
    switch (s)
    {
        case RackSlot::filter:     outputID = FilterProcessor::IDs::output; break;
        case RackSlot::distortion: outputID = DistortionProcessor::IDs::output; break;
        case RackSlot::tape:       outputID = TapeProcessor::IDs::output; break;
        case RackSlot::comp:       outputID = CompProcessor::IDs::output; break;
        case RackSlot::crush:      outputID = CrushProcessor::IDs::output; break;
        case RackSlot::noise:      outputID = NoiseProcessor::IDs::output; break;
        case RackSlot::delay:      outputID = DelayProcessor::IDs::output; break;
        case RackSlot::reverb:     outputID = ReverbProcessor::IDs::output; break;
        default: return nullptr;
    }
    CCBModuleLayout::Context pc { ctx.state, outputID, info.onID, RackEngine::IDs::moduleRndAmount,
                                  ctx.drawers != nullptr ? &(*ctx.drawers)[(size_t) s] : nullptr,
                                  ctx.hostRate, ctx.latency };
    auto& en = ctx.engine;
    auto tempo = [&en] { return en.hasHostTempo(); };
    switch (s)
    {
        case RackSlot::filter:     return std::make_unique<FilterPanel> (pc, en.filter, RackEngine::IDs::filterAnalyzer, ctx.version);
        case RackSlot::distortion: return std::make_unique<DistortionPanel> (pc, en.distortion, en.distortionTap, ctx.version);
        case RackSlot::tape:       return std::make_unique<TapePanel> (pc, en.tape, en.tapeTap, ctx.version);
        case RackSlot::comp:       return std::make_unique<CompPanel> (pc, en.comp, RackEngine::IDs::compMeterSource, ctx.version);
        case RackSlot::crush:      return std::make_unique<CrushPanel> (pc, en.crush, ctx.version);
        case RackSlot::noise:      return std::make_unique<NoisePanel> (pc, en.noise, ctx.version);
        case RackSlot::delay:      return std::make_unique<DelayPanel> (pc, en.delay, tempo, ctx.version);
        case RackSlot::reverb:     return std::make_unique<ReverbPanel> (pc, en.reverb, tempo, ctx.version);
        default: break;
    }
    return nullptr;
}

void RackView::openDetail (RackSlot s)
{
    if (! isModule (s)) return;
    popup = nullptr;
    xyOverlay = nullptr;
    for (auto& ch : chips) ch->open = false;
    detailPanel = nullptr;
    detailSlot = s;
    detailPanel = createPanel (s);
    if (detailPanel == nullptr) { showOverview(); return; }
    detailHolder.addAndMakeVisible (*detailPanel);
    detailPanel->setBounds (0, 0, CCBModuleLayout::baseWidth, CCBModuleLayout::baseHeight);
    console.setVisible (false);
    nav.setVisible (true);
    detailHolder.setVisible (true);
    resized();
    detailPanel->tick();
    nav.repaint();
}

void RackView::showOverview()
{
    detailPanel = nullptr;
    detailSlot = RackSlot::count;
    nav.setVisible (false);
    detailHolder.setVisible (false);
    console.setVisible (true);
    layoutConsole (false);
}

std::vector<std::pair<RackSlot, juce::Rectangle<int>>> RackView::DetailNav::buttons() const
{
    std::vector<std::pair<RackSlot, juce::Rectangle<int>>> list;
    auto r = getLocalBounds().withTrimmedLeft (backButton().getWidth() + 12);
    const int w = r.getWidth() / numRackModules;
    for (auto s : view.ctx.controller.getOrder())
        if (isModule (s))
            list.push_back ({ s, r.removeFromLeft (w).reduced (3, 4) });
    return list;
}

void RackView::DetailNav::paint (juce::Graphics& g)
{
    const auto mouse = getMouseXYRelative();
    auto back = backButton().toFloat().reduced (2.0f, 4.0f);
    g.setColour (back.contains (mouse.toFloat()) ? col::text.withAlpha (0.15f) : col::panel);
    g.fillRoundedRectangle (back, 4.0f);
    g.setColour (col::text);
    g.setFont (CCBLookAndFeel::titleFont (14.0f));
    g.drawText (fr ("◀  OVERVIEW"), back, juce::Justification::centred);

    for (const auto& [s, r] : buttons())
    {
        const bool current = s == view.detailSlot;
        const auto a = rackAccent (s);
        const bool on = view.ctx.controller.isSlotOn (s);
        auto rf = r.toFloat();
        g.setColour (current ? a.withAlpha (0.22f) : (rf.contains (mouse.toFloat()) ? col::text.withAlpha (0.08f) : col::panel.withAlpha (0.7f)));
        g.fillRoundedRectangle (rf, 4.0f);
        g.setColour (current ? a : col::panelEdge);
        g.drawRoundedRectangle (rf.reduced (0.5f), 4.0f, current ? 1.4f : 1.0f);
        g.setColour (on ? a : col::dim);
        g.setFont (CCBLookAndFeel::titleFont (12.5f));
        g.drawText (rackSlotInfo (s).name, rf, juce::Justification::centred);
    }
}

void RackView::DetailNav::mouseUp (const juce::MouseEvent& e)
{
    if (backButton().contains (e.getPosition())) { view.showOverview(); return; }
    for (const auto& [s, r] : buttons())
        if (r.contains (e.getPosition()))
        {
            view.openDetail (s);
            return;
        }
}

//==============================================================================
juce::String RackView::footerText() const
{
    // Vue detaillee : le panneau du module a deja son propre pied de page
    if (detailPanel != nullptr)
        return {};
    juce::String f = fr ("latence ") + juce::String (ctx.latency ? ctx.latency() : 0) + fr (" éch.");
    const double sr = ctx.hostRate ? ctx.hostRate() : 0.0;
    if (sr > 0.0)
        f << "  //  " << juce::String (sr / 1000.0, 1) << " kHz";
    f << fr ("  //  clic sur un nom = vue détaillée  //  glisser un nom = déplacer  //  cadenas = ignoré par le RND global");
    return f;
}

void RackView::step()
{
    handleUpdateNowIfNeeded();
    for (auto& s : strips) s->tick();
    for (auto& c : chips) c->tick();
    xyColumn.tick();
    if (popup != nullptr) popup->tick();
    if (xyOverlay != nullptr) xyOverlay->tick();
    if (detailPanel != nullptr)
    {
        detailPanel->tick();
        detailPanel->advanceScreen (1.0f / 30.0f);
    }
    const auto f = footerText();
    if (f != footer) { footer = f; repaint (0, H - 28, W, 28); }
    repaint (1240, 12, 150, 44);
}

void RackView::timerCallback()
{
    for (auto& s : strips) s->tick();
    for (auto& c : chips) c->tick();
    xyColumn.tick();
    if (popup != nullptr) popup->tick();
    if (xyOverlay != nullptr) xyOverlay->tick();
    if (detailPanel != nullptr) detailPanel->tick();
    const auto f = footerText();
    if (f != footer) { footer = f; repaint (0, H - 28, W, 28); }
    repaint (1240, 12, 150, 44);
}

juce::StringArray RackView::findLayoutProblems() const
{
    juce::StringArray problems;
    std::vector<std::pair<juce::String, juce::Rectangle<int>>> items;
    for (auto* c : std::initializer_list<const juce::Component*> { &presets, &rnd, &rndAmount, &input, &output, &mix, &bypass })
        items.push_back ({ c->getName().isNotEmpty() ? c->getName() : juce::String ("en-tete"), c->getBounds() });
    items.push_back ({ "titre", { 20, 12, 198, 40 } });
    items.push_back ({ "niveaux", { 1252, 18, 128, 32 } });
    items.push_back ({ "console", console.getBounds() });
    items.push_back ({ "pied de page", { 20, H - 24, W - 40, 20 } });
    for (size_t i = 0; i < items.size(); ++i)
    {
        if (! getLocalBounds().contains (items[i].second))
            problems.add (items[i].first + " depasse de la fenetre");
        for (size_t j = i + 1; j < items.size(); ++j)
            if (items[i].second.intersects (items[j].second))
                problems.add (items[i].first + " chevauche " + items[j].first);
    }
    // Console : elements cote a cote, sans chevauchement, dans la largeur
    std::vector<const juce::Component*> cs;
    for (auto& s : strips) cs.push_back (s.get());
    for (auto& c : chips) cs.push_back (c.get());
    cs.push_back (&xyColumn);
    for (size_t i = 0; i < cs.size(); ++i)
    {
        if (! console.getLocalBounds().contains (cs[i]->getBounds()))
            problems.add ("element de console hors cadre : " + juce::String ((int) i));
        for (size_t j = i + 1; j < cs.size(); ++j)
            if (cs[i]->getBounds().intersects (cs[j]->getBounds()))
                problems.add ("elements de console " + juce::String ((int) i) + " et " + juce::String ((int) j) + " se chevauchent");
    }
    // Contenu des tranches : rien ne deborde
    for (auto& s : strips)
        for (auto* child : s->getChildren())
            if (child->isVisible() && ! s->getLocalBounds().contains (child->getBounds()))
                problems.add (juce::String (rackSlotInfo (s->getSlot()).name) + " : un element deborde de la tranche");
    return problems;
}

} // namespace ccb
