#include "plugin/PluginEditor.h"

namespace fm
{
// ---------------------------------------------------------------------------------------------- drag
void DragHandle::paint (juce::Graphics& g)
{
    // A kit key with grip dots: drag it into Live.
    const auto r = getLocalBounds().toFloat();
    lvrs::Kit::key (g, r, dragging, ui::kFinish);
    if (isMouseOver() && ! dragging) { g.setColour (juce::Colours::white.withAlpha (0.05f)); g.fillRoundedRectangle (r, 3.0f); }
    g.setColour (dragging ? ui::accent : ui::dim);
    for (int i = 0; i < 3; ++i) for (int k = 0; k < 2; ++k) g.fillEllipse (13.0f + (float) k * 4.5f, r.getCentreY() - 5.5f + (float) i * 4.5f, 2.2f, 2.2f);
    const auto f = ui::word (12.5f);
    g.setColour (dragging ? ui::accent : ui::ink);
    lvrs::text (g, "Drag MIDI", 18.0f, r.getCentreY() - f.getHeight() * 0.5f, r.getWidth() - 20.0f, f, juce::Justification::centred);
}

void DragHandle::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging || e.getDistanceFromDragStart() < 4) return;
    dragging = true;
    repaint();
    const auto f = proc.writeDragFile();
    if (f.existsAsFile()) juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this, [this] { dragging = false; repaint(); });
}

// ---------------------------------------------------------------------------------------------- editor
FillMakerEditor::FillMakerEditor (FillMakerProcessor& p)
    : AudioProcessorEditor (p), proc (p), generation (p), variation (p), roll (p),
      loop (p, "auditionLoop", "Loop", "Audition loops until you stop it"),
      playMode (p, "playMode", "In Live", "With Live playing: Off, loop the fill, or play it at the end of every phrase"),
      phrase (p, "phrase", "Phrase", "How long a phrase is: the fill plays in its last bars"),
      drag (p)
{
    setLookAndFeel (&look);
    setWantsKeyboardFocus (true);
    addAndMakeVisible (face);
    face.setBounds (0, 0, 1280, 820);
    for (auto* c : std::initializer_list<juce::Component*> { &generation, &variation, &roll, &presets, &savePreset, &prevPreset, &nextPreset, &audition,
                                                              &zoomIn, &zoomOut, &zoomFit, &exportMidi, &fileButton, &loop, &playMode, &phrase, &drag, &structure, &status, &help })
        face.addAndMakeVisible (*c);
    face.addAndMakeVisible (glass);
    help.onScale = [this] (int pct) { setScale (pct); };
    generation.generate.onClick = [this] { proc.generate(); };
    generation.regenerate.onClick = [this] { proc.regenerate(); };
    generation.mutate.onClick = [this] { doMutate(); };
    variation.undo.onClick = [this] { proc.undo(); };
    variation.redo.onClick = [this] { proc.redo(); };
    audition.getProperties().set ("style", "lamp");
    audition.setTooltip ("Hear the fill now, without starting Live (Space)");
    audition.onClick = [this] { proc.auditioning() ? proc.stopAudition() : proc.audition(); };
    zoomIn.onClick = [this] { roll.zoomBy (1.4); };
    zoomOut.onClick = [this] { roll.zoomBy (1.0 / 1.4); };
    zoomFit.onClick = [this] { roll.fit(); };
    savePreset.setButtonText ("Save");
    prevPreset.setTooltip ("The previous preset");
    nextPreset.setTooltip ("The next preset");
    zoomIn.setTooltip ("Zoom in");
    zoomOut.setTooltip ("Zoom out");
    zoomFit.setTooltip ("Fit the whole fill");
    exportMidi.setTooltip ("Save the fill as a standard MIDI file (timing, lengths, pitch, velocity, tempo)");
    exportMidi.onClick = [this] {
        chooser = std::make_unique<juce::FileChooser> ("Export MIDI", juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Fill " + juce::String::toHexString ((juce::int64) proc.seed()).toUpperCase() + ".mid"), "*.mid");
        juce::Component::SafePointer<FillMakerEditor> safe (this);
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [safe] (const juce::FileChooser& fc) {
            if (safe == nullptr || fc.getResult() == juce::File()) return;
            juce::String err;
            auto f = fc.getResult().withFileExtension ("mid");
            if (! safe->proc.exportMidi (f, 1, &err)) juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Export MIDI", err);
            else safe->status.setText ("Exported " + f.getFileName(), juce::dontSendNotification);
        });
    };
    fileButton.setTooltip ("Save or load a pattern, or export several repeats");
    fileButton.onClick = [this] { fileMenu(); };
    savePreset.setTooltip ("Save these settings (pitch pool too, and optionally the pattern) as a user preset");
    savePreset.onClick = [this] { savePresetDialog(); };
    prevPreset.onClick = [this] { const int n = presets.getNumItems(); if (n > 0) presets.setSelectedItemIndex ((presets.getSelectedItemIndex() - 1 + n) % n); };
    nextPreset.onClick = [this] { const int n = presets.getNumItems(); if (n > 0) presets.setSelectedItemIndex ((presets.getSelectedItemIndex() + 1) % n); };
    presets.setTooltip ("Factory and user presets. Factory presets keep your pitch pool");
    presets.onChange = [this] {
        const int id = presets.getSelectedId();
        if (id >= 1 && id <= (int) factoryPresets().size()) proc.applyPreset (factoryPresets()[(size_t) id - 1]);
        else if (id > 1000 && id - 1001 < (int) userPresetFiles.size())
        {
            juce::String err;
            if (! proc.loadUserPreset (userPresetFiles[(size_t) (id - 1001)], &err)) juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Preset", err);
        }
        shownPreset = proc.presetName();
    };
    buildPresetMenu();
    structure.setFont (ui::mono (10.0f));
    structure.setColour (juce::Label::textColourId, ui::faint);
    structure.setMinimumHorizontalScale (0.7f);
    status.setFont (ui::mono (10.5f));
    status.setColour (juce::Label::textColourId, ui::faint);
    status.setJustificationType (juce::Justification::centredLeft);
    spotlight = std::make_unique<lvrs::Spotlight> (p, face);
    spotlight->onReveal = [this] (const juce::String&, juce::Component& c) {
        if (const int t = variation.tabOf (c); t >= 0) variation.showTab (t);
    };
    face.addAndMakeVisible (*spotlight);
    setScale ((int) proc.state().state.getProperty ("uiScale", 100));
    startTimerHz (30);
}

FillMakerEditor::~FillMakerEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void FillMakerEditor::buildPresetMenu()
{
    presets.clear (juce::dontSendNotification);
    auto* root = presets.getRootMenu();
    juce::String cat;
    const auto& f = factoryPresets();
    for (size_t i = 0; i < f.size(); ++i)
    {
        if (f[i].category != cat) { cat = f[i].category; root->addSectionHeader (cat.toUpperCase()); }
        root->addItem ((int) i + 1, f[i].name);
    }
    userPresetFiles.clear();
    for (const auto& file : listUserPresets (userPresetFolder())) userPresetFiles.push_back (file);
    if (! userPresetFiles.empty())
    {
        root->addSectionHeader ("USER");
        for (size_t i = 0; i < userPresetFiles.size(); ++i) root->addItem (1001 + (int) i, userPresetFiles[i].getFileNameWithoutExtension());
    }
    for (int i = 0; i < presets.getNumItems(); ++i)
        if (presets.getItemText (i) == proc.presetName()) { presets.setSelectedItemIndex (i, juce::dontSendNotification); break; }
    shownPreset = proc.presetName();
}

void FillMakerEditor::savePresetDialog()
{
    auto* w = new juce::AlertWindow ("Save preset", "A name for these settings:", juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor ("name", proc.presetName() == "Init" ? juce::String ("My fill") : proc.presetName());
    w->addComboBox ("pattern", { "Settings only", "Settings and this pattern" });
    w->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<FillMakerEditor> safe (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int r) {
        if (safe != nullptr && r == 1)
        {
            juce::String err;
            const auto name = w->getTextEditorContents ("name");
            const bool withPattern = w->getComboBoxComponent ("pattern")->getSelectedItemIndex() == 1;
            if (! safe->proc.saveUserPreset (name, withPattern, &err)) juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Save preset", err);
            safe->buildPresetMenu();
        }
    }), true);
}

void FillMakerEditor::fileMenu()
{
    juce::PopupMenu m;
    m.addItem (1, "Save pattern...");
    m.addItem (2, "Load pattern...");
    m.addSeparator();
    m.addItem (3, "Export MIDI, 2 repeats...");
    m.addItem (4, "Export MIDI, 4 repeats...");
    m.addSeparator();
    m.addItem (5, "Show user presets folder");
    juce::Component::SafePointer<FillMakerEditor> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&fileButton), [safe] (int r) {
        if (safe == nullptr || r == 0) return;
        auto& ed = *safe;
        const auto folder = userPresetFolder().getParentDirectory().getChildFile ("Patterns");
        if (r == 5) { userPresetFolder().createDirectory(); userPresetFolder().revealToUser(); return; }
        const bool save = r != 2;
        const juce::String wild = r >= 3 ? "*.mid" : "*.fillpattern";
        folder.createDirectory();
        ed.chooser = std::make_unique<juce::FileChooser> (r == 1 ? "Save pattern" : r == 2 ? "Load pattern" : "Export MIDI",
                                                          r >= 3 ? juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Fill.mid") : folder.getChildFile ("Fill.fillpattern"), wild);
        ed.chooser->launchAsync ((save ? juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting : juce::FileBrowserComponent::openMode)
                                     | juce::FileBrowserComponent::canSelectFiles,
                                 [safe, r] (const juce::FileChooser& fc) {
                                     if (safe == nullptr || fc.getResult() == juce::File()) return;
                                     juce::String err;
                                     bool ok = true;
                                     if (r == 1) ok = safe->proc.savePattern (fc.getResult().withFileExtension ("fillpattern"), &err);
                                     else if (r == 2) ok = safe->proc.loadPattern (fc.getResult(), &err);
                                     else ok = safe->proc.exportMidi (fc.getResult().withFileExtension ("mid"), r == 3 ? 2 : 4, &err);
                                     if (! ok) juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Pattern", err);
                                 });
    });
}

void FillMakerEditor::doMutate()
{
    if (! roll.selection().empty()) proc.mutate (0.0, -1.0, roll.selection());
    else if (roll.hasRegion()) proc.mutate (roll.regionStart(), roll.regionEnd());
    else proc.mutate();
}

bool FillMakerEditor::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress ('z', juce::ModifierKeys::commandModifier, 0)) { proc.undo(); return true; }
    if (k == juce::KeyPress ('z', juce::ModifierKeys::commandModifier | juce::ModifierKeys::shiftModifier, 0)) { proc.redo(); return true; }
    if (k.getModifiers().isAnyModifierKeyDown()) return false;
    switch (juce::CharacterFunctions::toLowerCase (k.getTextCharacter()))
    {
        case 'g': proc.generate(); return true;
        case 'r': proc.regenerate(); return true;
        case 'm': doMutate(); return true;
        case ' ': proc.auditioning() ? proc.stopAudition() : proc.audition(); return true;
        default: return false;
    }
}

void FillMakerEditor::timerCallback()
{
    roll.refresh();
    generation.refresh();
    variation.refresh();
    const bool on = proc.auditioning();
    audition.setButtonText (on ? "Stop" : "Audition");
    if ((bool) audition.getProperties().getWithDefault ("lit", false) != on) { audition.getProperties().set ("lit", on); audition.repaint(); }
    phrase.setVisible (juce::roundToInt (proc.state().getRawParameterValue ("playMode")->load()) == 2);
    if (structure.getText() != proc.structure()) { structure.setText (proc.structure(), juce::dontSendNotification); structure.setTooltip (proc.structure()); }
    const auto& pt = proc.pattern();
    const double bars = pt.length / pt.beatsPerBar;
    const auto dot = juce::String::fromUTF8 (" \xc2\xb7 ");
    const juce::String st = juce::String ((int) pt.events.size()) + " notes" + dot + juce::String (bars, bars == std::floor (bars) ? 0 : 2) + (bars == 1.0 ? " bar" : " bars")
                          + dot + juce::String (proc.hostBpm(), 1) + " BPM";
    if (status.getText() != st && ! status.getText().startsWith ("Exported")) status.setText (st, juce::dontSendNotification);
    if (proc.presetName() != shownPreset) buildPresetMenu();
    updateHelp();
}

void FillMakerEditor::paint (juce::Graphics& g) { g.fillAll (juce::Colour (0xff161615)); }   // the face covers it

// The face: the rails, the plate, its screws, the wordmark and badge, the column seams and the pattern's screen.
// Positions are the mockup's (design/fill-maker-mockup.html), in the 1280 x 820 face.
void FillMakerEditor::paintFace (juce::Graphics& g)
{
    using namespace lvrs;
    g.fillAll (juce::Colour (0xff161615));
    {
        static const juce::Image rl = image ("rail-left@2x.png"), rr = image ("rail-right@2x.png"), plate = image ("plate-graphite@2x.png");
        juce::Path l; l.addRoundedRectangle (10.0f, 10.0f, 18.0f, 800.0f, 4.0f, 4.0f, true, false, true, false);
        juce::Path r; r.addRoundedRectangle (1252.0f, 10.0f, 18.0f, 800.0f, 4.0f, 4.0f, false, true, false, true);
        { juce::Graphics::ScopedSaveState ss (g); g.reduceClipRegion (l); drawImage (g, rl, { 10.0f, 10.0f, 18.0f, 800.0f }); }
        { juce::Graphics::ScopedSaveState ss (g); g.reduceClipRegion (r); drawImage (g, rr, { 1252.0f, 10.0f, 18.0f, 800.0f }); }
        drawImage (g, plate, { 28.0f, 10.0f, 1224.0f, 800.0f });
        g.setColour (juce::Colours::white.withAlpha (0.1f)); g.fillRect (28.0f, 10.0f, 1224.0f, 1.0f);
    }
    for (auto [x, y] : { std::pair { 35.0f, 17.0f }, { 1236.0f, 17.0f }, { 35.0f, 794.0f }, { 1236.0f, 794.0f } })
    {   // the countersunk screws (K9), as Scatter's
        const auto r = juce::Rectangle<float> (x, y, 9.0f, 9.0f);
        g.setColour (juce::Colours::white.withAlpha (0.08f)); g.fillEllipse (r.translated (0.0f, 1.0f));
        juce::ColourGradient head (juce::Colour (0xff3a3b40), x + 3.0f, y + 2.7f, juce::Colour (0xff0d0e10), x + 8.0f, y + 8.0f, true);
        g.setGradientFill (head); g.fillEllipse (r);
    }
    engraved (g, "FILL MAKER", 52.0f, 26.0f, 260.0f, Type::barlow (22.0f, 600, 0.3f), juce::Justification::left, juce::Colour (0xffcfd2d6), ui::kFinish);
    caption (g, "Preset", 300.0f, 34.0f, ui::kFinish);
    {   // the Aperture badge, pressed into the plate (K11)
        const auto t = juce::AffineTransform::scale (32.0f / 210.0f).translated (1196.0f, 22.0f);
        g.setColour (juce::Colours::black.withAlpha (0.8f)); g.fillPath (aperturePath(), t.translated (0.0f, -1.0f));
        g.setColour (juce::Colours::white.withAlpha (0.07f)); g.fillPath (aperturePath(), t.translated (0.0f, 1.0f));
        g.setColour (juce::Colour (0xff9a9ea5)); g.fillPath (aperturePath(), t);
    }
    caption (g, "Pattern", 352.0f, 82.0f, ui::kFinish);
    seam (g, 342.0f, 76.0f, 672.0f, ui::kFinish);
    seam (g, 940.0f, 76.0f, 672.0f, ui::kFinish);
    Kit::screen (g, roll.getBounds().toFloat(), ui::kFinish);   // live: in a cached layer large images came out blank
}

void FillMakerEditor::setScale (int percent)
{
    const int pct = percent == 125 || percent == 150 || percent == 200 ? percent : 100;
    proc.state().state.setProperty ("uiScale", pct, nullptr);   // a property of the saved state, not a parameter
    help.scale = pct;
    const float k = (float) pct / 100.0f;
    face.setTransform (juce::AffineTransform::scale (k));
    setSize (juce::roundToInt (1280.0f * k), juce::roundToInt (820.0f * k));
    help.repaint();
}

// The help line follows the mouse: the nearest component with a tooltip gives the words, the nearest with a name
// (or a button's text) the name.
void FillMakerEditor::updateHelp()
{
    auto* under = juce::Desktop::getInstance().getMainMouseSource().getComponentUnderMouse();
    if (under == helpFor && helpShown) return;
    helpFor = under;
    helpShown = true;
    juce::String name, tip;
    for (auto* c = under; c != nullptr && c != &face; c = c->getParentComponent())
    {
        if (tip.isEmpty()) if (auto* t = dynamic_cast<juce::TooltipClient*> (c)) tip = t->getTooltip();
        if (name.isEmpty()) name = c->getName().isNotEmpty() ? c->getName() : dynamic_cast<juce::TextButton*> (c) != nullptr ? dynamic_cast<juce::TextButton*> (c)->getButtonText() : juce::String();
        if (tip.isNotEmpty() && name.isNotEmpty()) break;
    }
    if (under == nullptr || ! face.isParentOf (under) || tip.isEmpty())
    {
        name = {};
        tip = "G generate, R regenerate, M mutate, Space audition. Drag MIDI into Live, or Export MIDI.";
    }
    else if (name.isEmpty()) name = "Pattern";
    help.set (name, tip);
}

void HelpLine::set (const juce::String& n, const juce::String& t)
{
    if (n == name && t == text) return;
    name = n; text = t;
    repaint();
}

void HelpLine::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    lvrs::Kit::display (g, r, ui::kFinish);
    const auto f = ui::mono (10.5f);
    const float top = r.getCentreY() - f.getHeight() * 0.5f;
    float x = 14.0f;
    if (name.isNotEmpty())
    {
        g.setColour (ui::accent);
        lvrs::text (g, name, x, top, 200.0f, f);
        x += lvrs::textWidth (f, name) + 12.0f;
    }
    g.setColour (ui::ink);
    lvrs::text (g, text, x, top, r.getWidth() - x - 80.0f, f);
    g.setColour (ui::line); g.fillRect (r.getRight() - 62.0f, 5.0f, 1.0f, r.getHeight() - 10.0f);
    g.setColour (ui::dim);
    lvrs::text (g, juce::String (scale) + "%", r.getRight() - 56.0f, top, 36.0f, f, juce::Justification::right);
    lvrs::downTriangle (g, r.getRight() - 13.0f, r.getCentreY(), 5.0f, ui::dim);
}

void HelpLine::mouseDown (const juce::MouseEvent& e)
{
    if (e.x < getWidth() - 62) return;
    juce::PopupMenu m;
    for (int p : { 100, 125, 150, 200 }) m.addItem (p, juce::String (p) + "%", true, p == scale);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [this] (int r) { if (r > 0 && onScale) onScale (r); });
}

void FillMakerEditor::resized()
{
    // Positions in the face (the mockup's), whatever the window size.
    presets.setBounds (352, 26, 220, 28);
    prevPreset.setBounds (582, 26, 28, 28);
    nextPreset.setBounds (616, 26, 28, 28);
    savePreset.setBounds (652, 26, 60, 28);
    generation.setBounds (32, 76, 300, 672);   // 20 px of room left of the column, for the first knobs' words
    variation.setBounds (950, 76, 278, 672);
    structure.setBounds (418, 76, 410, 20);
    zoomOut.setBounds (838, 76, 24, 22);
    zoomIn.setBounds (868, 76, 24, 22);
    zoomFit.setBounds (898, 76, 32, 22);
    roll.setBounds (352, 106, 578, 548);
    glass.setScreen (roll.getBounds(), ui::kFinish);
    audition.setBounds (352, 668, 132, 32);
    loop.setBounds (492, 668, 72, 32);
    playMode.setBounds (580, 664, 130, 42);
    phrase.setBounds (718, 664, 130, 42);
    status.setBounds (352, 716, 260, 24);
    fileButton.setBounds (620, 716, 80, 28);
    exportMidi.setBounds (708, 716, 104, 28);
    drag.setBounds (820, 716, 110, 28);
    help.setBounds (52, 768, 1176, 24);
    if (spotlight != nullptr) spotlight->setBounds (face.getLocalBounds());
}
} // namespace fm
