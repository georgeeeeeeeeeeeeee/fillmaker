#include "plugin/Panels.h"

#include <map>

namespace fm
{
// ---------------------------------------------------------------------------------------------- generation
GenerationPanel::GenerationPanel (FillMakerProcessor& p)
    : proc (p),
      density (p, "density", "Density", "How many hits: low leaves space, high makes rolls and clusters", ui::accent, true),
      complexity (p, "complexity", "Complexity", "Syncopation, odd subdivisions, irregular groupings, displacement", ui::accent, true),
      swing (p, "swing", "Swing", "Off-beat 16ths (8ths on an 8th grid) pushed late"),
      humanise (p, "humanise", "Humanise", "Small random timing displacement"),
      customLength (p, "customLength", "Beats", "Length when Length is Custom"),
      customSub (p, "customSub", "Per beat", "Steps per beat when Resolution is Custom"),
      velBase (p, "velBase", "Velocity", "The base velocity"),
      velVar (p, "velVar", "Variation", "Random velocity variation"),
      accent (p, "accent", "Accents", "How many and how strong"),
      ghost (p, "ghost", "Ghosts", "Quiet notes on weak positions"),
      curveDepth (p, "curveDepth", "Depth", "How strongly the curve shapes velocity"),
      length (p, "length", "Length", "How long the fill is"),
      resolution (p, "resolution", "Resolution", "The grid it's built on (engines may switch subdivision along the way)"),
      curve (p, "curve", "Curve", "Velocity across the fill")
{
    generate.getProperties().set ("style", "big");
    generate.setTooltip ("A new fill (G). With the seed locked, the same one again");
    styleAction (regenerate, ui::raised, ui::text);
    regenerate.setTooltip ("The same seed with the current settings (R): turn a knob, regenerate, compare");
    styleAction (mutate, ui::raised, ui::accent);
    mutate.setTooltip ("Change this fill, keeping Preservation's share of it (M). With notes selected or a ruler region, only there");
    for (auto* c : std::initializer_list<juce::Component*> { &generate, &regenerate, &mutate, &density, &complexity, &swing, &humanise, &customLength, &customSub,
                                                              &velBase, &velVar, &accent, &ghost, &curveDepth, &length, &resolution, &curve })
        addAndMakeVisible (*c);
    behaviour.setSliderStyle (juce::Slider::LinearHorizontal);
    behaviour.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    behaviour.setRepaintsOnMouseActivity (true);
    behaviour.setName ("Behaviour");
    behaviour.setTooltip ("The fill's personality: familiar structures and beat-aware accents, through to displacement, odd groupings, extremes and silences");
    addAndMakeVisible (behaviour);
    behaviourAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.state(), "behaviour", behaviour);
    lvrs::Spotlight::tag (behaviour, "behaviour");
    behaviour.setDoubleClickReturnValue (true, 25.0);
    behaviourValue.setFont (ui::mono (12.0f));
    behaviourValue.setJustificationType (juce::Justification::centred);
    behaviourValue.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (behaviourValue);
    refresh();
}

void GenerationPanel::refresh()
{
    const bool customLen = juce::roundToInt (proc.state().getRawParameterValue ("length")->load()) == (int) LengthChoice::custom;
    const bool customRes = juce::roundToInt (proc.state().getRawParameterValue ("resolution")->load()) == (int) Resolution::custom;
    customLength.setAlpha (customLen ? 1.0f : 0.45f);
    customSub.setAlpha (customRes ? 1.0f : 0.45f);
    const float b = proc.state().getRawParameterValue ("behaviour")->load();
    const juce::String t = b < 0.5f ? "CONVENTIONAL" : b > 99.5f ? "UNHINGED" : juce::String (juce::roundToInt (b)) + "%";
    if (behaviourValue.getText() != t) behaviourValue.setText (t, juce::dontSendNotification);
    behaviourValue.setColour (juce::Label::textColourId, ui::text);
}

// Laid out to the mockup (design/fill-maker-mockup.html): the panel is the left column, 280 x 672.
void GenerationPanel::paint (juce::Graphics& g)
{
    g.addTransform (juce::AffineTransform::translation (20.0f, 0.0f));   // the column starts 20 px in (see the editor)
    heading (g, { 0, 122, 280, 14 }, "Generation");
    heading (g, { 0, 254, 280, 14 }, "Behaviour");
    for (int i = 0; i <= 10; ++i)   // the scale under the slot
    {
        g.setColour (juce::Colour (0xff4a4d53));
        g.fillRect (2.0f + (float) i * 27.6f, 291.0f, 1.0f, i % 5 == 0 ? 6.0f : 3.0f);
    }
    const auto ends = lvrs::Type::condensed (9.5f, 600, 0.16f);
    lvrs::engraved (g, "CONVENTIONAL", 0.0f, 304.0f, 120.0f, ends, juce::Justification::left, {}, ui::kFinish);
    lvrs::engraved (g, "UNHINGED", 160.0f, 304.0f, 120.0f, ends, juce::Justification::right, {}, ui::kFinish);
    heading (g, { 0, 480, 280, 14 }, "Velocity");
}

void GenerationPanel::resized()
{
    constexpr int X = 20;   // the column starts 20 px in, so the first knobs' names and values have room
    generate.setBounds (X + 0, 2, 280, 60);
    regenerate.setBounds (X + 0, 74, 136, 30);
    mutate.setBounds (X + 144, 74, 136, 30);
    density.placeAt (X + 70.0f, 170.0f);
    complexity.placeAt (X + 210.0f, 170.0f);
    behaviour.setBounds (X + -8, 266, 296, 30);   // the slot runs 0..280; the thumb's centre travels it all
    behaviourValue.setBounds (X + 100, 302, 80, 14);
    length.setBounds (X + 0, 328, 136, 44);
    resolution.setBounds (X + 144, 328, 136, 44);
    customLength.placeAt (X + 26.0f, 412.0f);
    customSub.placeAt (X + 94.0f, 412.0f);
    swing.placeAt (X + 162.0f, 412.0f);
    humanise.placeAt (X + 230.0f, 412.0f);
    velBase.placeAt (X + 26.0f, 522.0f);
    velVar.placeAt (X + 94.0f, 522.0f);
    accent.placeAt (X + 162.0f, 522.0f);
    ghost.placeAt (X + 230.0f, 522.0f);
    curve.setBounds (X + 0, 594, 136, 44);
    curveDepth.placeAt (X + 230.0f, 616.0f);
}

// ---------------------------------------------------------------------------------------------- pool
PoolView::PoolView (FillMakerProcessor& p) : proc (p) {}

PoolView::Col PoolView::colAt (int x) const noexcept
{
    const int w = getWidth();
    if (x < 24) return Col::enable;
    if (x < 96) return Col::pitch;
    if (x < 96 + (w - 120) / 2) return Col::weight;
    if (x < w - 24) return Col::probability;
    return Col::remove;
}

juce::Rectangle<int> PoolView::cell (int row, Col c) const noexcept
{
    const int y = 18 + (row - scroll) * rowHeight(), w = getWidth(), h = rowHeight();
    const int wW = (w - 120) / 2;
    switch (c)
    {
        case Col::enable: return { 0, y, 24, h };
        case Col::pitch: return { 24, y, 72, h };
        case Col::weight: return { 96, y, wW, h };
        case Col::probability: return { 96 + wW, y, w - 24 - 96 - wW, h };
        case Col::remove: return { w - 24, y, 24, h };
        case Col::none: default: return {};
    }
}

void PoolView::paint (juce::Graphics& g)
{
    const auto pool = proc.pool();
    g.setFont (ui::label (9.5f));
    g.setColour (ui::faint);
    g.drawText ("PITCH", cell (scroll, Col::pitch).withY (0).withHeight (16), juce::Justification::centredLeft);
    g.drawText ("WEIGHT", cell (scroll, Col::weight).withY (0).withHeight (16), juce::Justification::centredLeft);
    g.drawText ("PROBABILITY", cell (scroll, Col::probability).withY (0).withHeight (16), juce::Justification::centredLeft);
    g.saveState();
    g.reduceClipRegion (getLocalBounds().withTrimmedTop (18));
    for (int i = 0; i < (int) pool.size(); ++i)
    {
        const auto& e = pool[(size_t) i];
        const auto row = cell (i, Col::enable).getUnion (cell (i, Col::remove));
        if (row.getBottom() < 18 || row.getY() > getHeight()) continue;
        g.setColour (i % 2 ? ui::panel : ui::raised.withAlpha (0.5f));
        g.fillRect (row);
        const auto en = cell (i, Col::enable).reduced (6).toFloat();
        g.setColour (e.enabled ? ui::cool : ui::line);
        g.fillRoundedRectangle (en, 2.0f);
        g.setColour (e.enabled ? ui::text : ui::faint);
        g.setFont (ui::mono (11.5f));
        g.drawText (noteName (e.pitch) + "  " + juce::String (e.pitch), cell (i, Col::pitch).reduced (4, 0), juce::Justification::centredLeft);
        const auto bar = [&] (juce::Rectangle<int> r, float v, juce::Colour c) {
            auto b = r.reduced (4, 7).toFloat();
            g.setColour (ui::line);
            g.fillRoundedRectangle (b, 2.0f);
            g.setColour (c.withAlpha (e.enabled ? 1.0f : 0.35f));
            g.fillRoundedRectangle (b.withWidth (b.getWidth() * v), 2.0f);
        };
        bar (cell (i, Col::weight), e.weight, juce::Colour (0xff9d8fe0));   // data: the palette's violet, not ochre (D2)
        bar (cell (i, Col::probability), e.probability, ui::cool);
        g.setColour (ui::faint);
        g.drawText ("x", cell (i, Col::remove), juce::Justification::centred);
    }
    g.restoreState();
    if (pool.empty())
    {
        g.setColour (ui::dim);
        g.setFont (juce::FontOptions (12.0f));
        g.drawText ("No pool: any pitch in the range", getLocalBounds().withTrimmedTop (18), juce::Justification::centred);
    }
}

void PoolView::resized() {}

void PoolView::apply (std::vector<PitchEntry> pool)
{
    proc.setPool (std::move (pool));
    repaint();
    if (auto* parent = getParentComponent()) parent->repaint();
}

void PoolView::mouseDown (const juce::MouseEvent& e)
{
    auto pool = proc.pool();
    const int row = scroll + (e.y - 18) / rowHeight();
    if (e.y < 18 || row < 0 || row >= (int) pool.size()) return;
    dragging = colAt (e.x);
    dragRow = row;
    dragStartY = (float) e.y;
    dragStartPitch = pool[(size_t) row].pitch;
    if (dragging == Col::enable) { pool[(size_t) row].enabled = ! pool[(size_t) row].enabled; apply (pool); dragging = Col::none; }
    else if (dragging == Col::remove) { pool.erase (pool.begin() + row); apply (pool); dragging = Col::none; }
    else mouseDrag (e);
}

void PoolView::mouseDrag (const juce::MouseEvent& e)
{
    auto pool = proc.pool();
    if (dragRow < 0 || dragRow >= (int) pool.size()) return;
    auto& x = pool[(size_t) dragRow];
    if (dragging == Col::pitch)
    {
        x.pitch = std::clamp (dragStartPitch + (int) std::lround ((dragStartY - e.y) / 6.0f), 0, 127);
        apply (pool);
    }
    else if (dragging == Col::weight || dragging == Col::probability)
    {
        const auto c = cell (dragRow, dragging).reduced (4, 0);
        const float v = std::clamp ((float) (e.x - c.getX()) / std::max (1, c.getWidth()), 0.0f, 1.0f);
        (dragging == Col::weight ? x.weight : x.probability) = std::round (v * 100.0f) / 100.0f;
        apply (pool);
    }
}

void PoolView::mouseUp (const juce::MouseEvent&) { dragging = Col::none; dragRow = -1; }

void PoolView::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    auto pool = proc.pool();
    const int row = scroll + (e.y - 18) / rowHeight();
    if (colAt (e.x) == Col::pitch && row >= 0 && row < (int) pool.size())
    {
        pool[(size_t) row].pitch = std::clamp (pool[(size_t) row].pitch + (w.deltaY > 0 ? 1 : -1), 0, 127);
        apply (pool);
        return;
    }
    const int visible = std::max (1, (getHeight() - 18) / rowHeight());
    scroll = std::clamp (scroll + (w.deltaY > 0 ? -1 : 1), 0, std::max (0, (int) pool.size() - visible));
    repaint();
}

// ---------------------------------------------------------------------------------------------- history
HistoryStrip::HistoryStrip (FillMakerProcessor& p) : proc (p) {}

int HistoryStrip::first() const noexcept
{
    const int fit = std::max (1, (getWidth() - kCellsX - 4) / cellW);
    return std::max (0, proc.history().size() - fit);
}

int HistoryStrip::indexAt (int x) const noexcept
{
    if (x < kCellsX) return -1;
    const int i = first() + (x - kCellsX) / cellW;
    return i < proc.history().size() ? i : -1;
}

void HistoryStrip::paint (juce::Graphics& g)
{
    // In the kit's display window: where in the history this is (3/3), then one cell per entry, the current one ringed.
    const auto& h = proc.history();
    lvrs::Kit::display (g, getLocalBounds().toFloat(), ui::kFinish);
    const auto f = ui::mono (10.5f);
    const juce::String count = h.size() > 0 ? juce::String (h.cursor() + 1) + "/" + juce::String (h.size()) : juce::String ("-");
    g.setColour (ui::faint);
    lvrs::text (g, count, 9.0f, (float) getHeight() * 0.5f - f.getHeight() * 0.5f, 40.0f, f);
    for (int i = first(), k = 0; i < h.size(); ++i, ++k)
    {
        const auto r = juce::Rectangle<float> ((float) (kCellsX + k * cellW), 0.0f, (float) cellW, (float) getHeight()).reduced (3.0f, 9.0f);
        const auto& e = h.at (i);
        const bool cur = i == h.cursor();
        if (e.generated) { g.setColour (cur ? ui::accent : ui::dim.withAlpha (0.5f)); g.fillRoundedRectangle (r, 2.0f); }   // ochre: only the current one
        else { g.setColour (cur ? ui::cool : ui::cool.withAlpha (0.35f)); g.fillEllipse (r.withSizeKeepingCentre (5.0f, 5.0f)); }
        if (cur) { g.setColour (ui::text); g.drawRoundedRectangle (r.expanded (1.5f), 2.0f, 1.0f); }
    }
}

void HistoryStrip::mouseDown (const juce::MouseEvent& e)
{
    if (const int i = indexAt (e.x); i >= 0) proc.jumpToHistory (i);
    repaint();
}

void HistoryStrip::mouseMove (const juce::MouseEvent& e)
{
    const int i = indexAt (e.x);
    setTooltip (i >= 0 ? juce::String (i + 1) + ". " + proc.history().at (i).label + (proc.history().at (i).seed ? "  (seed " + juce::String::toHexString ((juce::int64) proc.history().at (i).seed).toUpperCase() + ")" : juce::String()) : juce::String());
}

void HistoryStrip::refresh()
{
    if (proc.history().size() != shownSize || proc.history().cursor() != shownCursor)
    {
        shownSize = proc.history().size();
        shownCursor = proc.history().cursor();
        repaint();
    }
}

// ---------------------------------------------------------------------------------------------- variation
VariationPanel::VariationPanel (FillMakerProcessor& p)
    : proc (p),
      preservation (p, "preservation", "Preservation", "Mutate keeps this much of the fill: 100% very subtle, 0% close to a new one", ui::accent, true),
      mTiming (p, "mTiming", "Timing", "Mutate: nudges and displacements"),
      mVelocity (p, "mVelocity", "Velocity", "Mutate: dynamics and accents"),
      mPitch (p, "mPitch", "Pitch", "Mutate: notes moved to other pitches"),
      mDensity (p, "mDensity", "Density", "Mutate: notes removed and added"),
      mStructure (p, "mStructure", "Structure", "Mutate: beats rearranged, motifs permuted"),
      mSubdivision (p, "mSubdivision", "Subdiv", "Mutate: a beat moved to another grid, a note turned into a ratchet"),
      mProbability (p, "mProbability", "Chance", "Mutate: some notes made to play only sometimes"),
      pool (p),
      pitchLow (p, "pitchLow", "Lowest", "Nothing below this pitch"),
      pitchHigh (p, "pitchHigh", "Highest", "Nothing above this pitch"),
      motion (p, "motion", "Motion", "How pitches move: Auto picks per phrase, by Behaviour"),
      grooveAware (p, "grooveAware", "Groove-aware", "Fills answer the groove: its pitches, its spaces, its feel, even its motifs", ui::accent),
      grooveStrength (p, "grooveStrength", "Strength", "How closely the fill relates to the groove", ui::accent, true),
      euclidSteps (p, "euclidSteps", "Steps", "Euclidean steps (Auto: from the grid, or odd counts when complex)"),
      euclidPulses (p, "euclidPulses", "Pulses", "Euclidean pulses (Auto: from Density)"),
      euclidRotation (p, "euclidRotation", "Rotate", "Euclidean rotation"),
      channel (p, "channel", "Channel", "The MIDI channel Fill Maker plays on"),
      ratchetMax (p, "ratchetMax", "Ratchet max", "The largest ratchet allowed (2 to 13 hits)"),
      poly (p, "polyRatio", "Polyrhythm", "Competing cycles (Auto chooses by complexity and behaviour)"),
      preview (p, "preview", "Preview sound", "The built-in voice: off, for Audition only, or also for what plays in Live"),
      thru (p, "midiThru", "MIDI thru", "Pass the track's MIDI (your groove) on to the drum track as well"),
      auditionMidi (p, "auditionMidi", "Audition to MIDI out", "Audition also plays your real kit (the drum track), not just the preview voice"),
      seedLock (p, "seedLock", "Lock", "Generate keeps this seed (repeatable: the same settings give the same fill)", ui::accent),
      history (p)
{
    static const char* const names[] = { "Variation", "Pitch", "Groove", "More" };
    for (int i = 0; i < 4; ++i)
    {
        auto& t = tabs[(size_t) i];
        t.setButtonText (names[i]);
        t.setClickingTogglesState (true);
        t.setRadioGroupId (77);
        t.getProperties().set ("style", "tab");
        t.onClick = [this, i] { if (tabs[(size_t) i].getToggleState()) showTab (i); };
        addAndMakeVisible (t);
    }
    for (int e = 0; e < kNumEngines; ++e)
    {
        static const char* const tips[] = { "Weighted chances per step: metric strength, density, what came before",
                                            "Evenly spread pulses, on steps that needn't match the bar",
                                            "Repeats inside an interval: 2 to 13 hits, irregular groupings, ramps",
                                            "A motif rearranged: rotated, reversed, intervals shuffled, fragmented",
                                            "Competing cycles: 3:4, 5:4, 7:8, 11:16 ..., across bar lines" };
        engineChips.add (new Chip (p, FillMakerProcessor::eid (e), kEngineNames[(size_t) e], tips[e]));
        addChildComponent (engineChips.getLast());
    }
    for (int g = 0; g < kNumGrammars; ++g)
    {
        static const char* const tips[] = { "Density rises through the fill", "Starts dense, thins out", "Concentrated clusters", "A motif, then an answer to it",
                                            "Intervals shorten", "Intervals lengthen", "Unexpected gaps", "Rhythmic and dynamic intensity rise",
                                            "Events pulled off their expected positions, more as it goes", "Motifs broken into pieces" };
        grammarChips.add (new Chip (p, FillMakerProcessor::gid (g), kGrammarNames[(size_t) g], tips[g], ui::accent));
        addChildComponent (grammarChips.getLast());
    }
    for (auto* c : std::initializer_list<juce::Component*> { &preservation, &mTiming, &mVelocity, &mPitch, &mDensity, &mStructure, &mSubdivision, &mProbability,
                                                              &pool, &pitchLow, &pitchHigh, &motion, &addPitch, &resetPool, &fromPattern,
                                                              &grooveAware, &grooveStrength, &follow, &capture, &importMidi, &clearGroove, &grooveText,
                                                              &euclidSteps, &euclidPulses, &euclidRotation, &channel, &ratchetMax, &poly, &preview, &thru, &auditionMidi })
        addChildComponent (*c);
    addPitch.onClick = [this] {
        auto pl = proc.pool();
        int next = pl.empty() ? 36 : pl.back().pitch + 1;
        pl.push_back ({ std::clamp (next, 0, 127), 0.5f, 1.0f, true });
        proc.setPool (pl);
        pool.repaint();
    };
    resetPool.onClick = [this] { proc.setPool (defaultPool()); pool.repaint(); };
    resetPool.setTooltip ("The first 16 pads of a Drum Rack (36-51), the first 8 on");
    fromPattern.onClick = [this] {
        std::vector<PitchEntry> pl;
        std::map<int, int> count;
        for (const auto& e : proc.pattern().events) count[e.pitch]++;
        int top = 1;
        for (auto [pt, n] : count) top = std::max (top, n);
        for (auto [pt, n] : count) pl.push_back ({ pt, std::max (0.1f, (float) n / top), 1.0f, true });
        if (! pl.empty()) { proc.setPool (pl); pool.repaint(); }
    };
    fromPattern.setTooltip ("The pitches the fill on screen uses, weighted by how often");
    follow.setClickingTogglesState (true);
    follow.setTooltip ("Keep the groove updated from the MIDI this track plays (its last two whole bars)");
    follow.onClick = [this] { proc.followInput = follow.getToggleState(); };
    capture.onClick = [this] { proc.captureGroove(); };
    capture.setTooltip ("Take the last two whole bars heard on MIDI in as the groove, now");
    importMidi.setTooltip ("A drum pattern from a MIDI file as the groove (for when MIDI in isn't available)");
    importMidi.onClick = [this] {
        chooser = std::make_unique<juce::FileChooser> ("Import a groove (MIDI file)", juce::File::getSpecialLocation (juce::File::userMusicDirectory), "*.mid;*.midi");
        juce::Component::SafePointer<VariationPanel> safe (this);
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe] (const juce::FileChooser& fc) {
            if (safe == nullptr || ! fc.getResult().existsAsFile()) return;
            juce::String err;
            if (! safe->proc.importGroove (fc.getResult(), &err)) juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Import", err);
            safe->refresh();
        });
    };
    clearGroove.onClick = [this] { proc.clearGroove(); refresh(); };
    grooveText.setFont (ui::word (12.0f));
    grooveText.setColour (juce::Label::textColourId, ui::dim);
    grooveText.setJustificationType (juce::Justification::topLeft);
    seedLabel.setFont (ui::mono (12.5f));
    seedLabel.setColour (juce::Label::textColourId, ui::text);
    seedLabel.setBorderSize ({ 0, 11, 0, 4 });
    seedLabel.setEditable (false, true);
    seedLabel.setTooltip ("The seed: double-click to type one (hex) and hear that fill again");
    seedLabel.onTextChange = [this] {
        const auto v = (uint32_t) seedLabel.getText().retainCharacters ("0123456789abcdefABCDEF").getHexValue64();
        if (v != 0) { proc.setSeed (v); proc.regenerate(); }
    };
    addAndMakeVisible (seedLabel);
    addAndMakeVisible (seedLock);
    addAndMakeVisible (history);
    historyText.setFont (ui::mono (10.5f));
    historyText.setColour (juce::Label::textColourId, ui::dim);
    historyText.setVisible (false);   // the strip shows where in the history this is; each entry's name is in the help line
    for (auto* b : { &undo, &redo }) { styleAction (*b, ui::raised, ui::text); addAndMakeVisible (*b); }
    undo.setTooltip ("Undo (Cmd+Z)");
    redo.setTooltip ("Redo (Cmd+Shift+Z)");
    preservation.setSide ("of this fill kept on Mutate");
    tabs[0].setToggleState (true, juce::dontSendNotification);
    showTab (0);
}

std::vector<juce::Component*> VariationPanel::tabComponents (int t)
{
    switch (t)
    {
        case 0:
        {
            std::vector<juce::Component*> v { &preservation, &mTiming, &mVelocity, &mPitch, &mDensity, &mStructure, &mSubdivision, &mProbability };
            for (auto* c : engineChips) v.push_back (c);
            for (auto* c : grammarChips) v.push_back (c);
            return v;
        }
        case 1: return { &pool, &pitchLow, &pitchHigh, &motion, &addPitch, &resetPool, &fromPattern };
        case 2: return { &grooveAware, &grooveStrength, &follow, &capture, &importMidi, &clearGroove, &grooveText };
        default: return { &euclidSteps, &euclidPulses, &euclidRotation, &channel, &ratchetMax, &poly, &preview, &thru, &auditionMidi };
    }
}

int VariationPanel::tabOf (const juce::Component& c)
{
    for (int i = 0; i < 4; ++i)
        for (auto* t : tabComponents (i))
            if (t == &c || t->isParentOf (&c)) return i;
    return -1;
}

void VariationPanel::showTab (int t)
{
    tab = t;
    for (int i = 0; i < 4; ++i)
    {
        tabs[(size_t) i].setToggleState (i == t, juce::dontSendNotification);
        for (auto* c : tabComponents (i)) c->setVisible (i == t);
    }
    resized();
    repaint();
}

void VariationPanel::refresh()
{
    history.refresh();
    const auto seedText = juce::String::toHexString ((juce::int64) proc.seed()).toUpperCase().paddedLeft ('0', 8);
    if (! seedLabel.isBeingEdited() && seedLabel.getText() != seedText) seedLabel.setText (seedText, juce::dontSendNotification);
    undo.setEnabled (proc.history().canUndo());
    redo.setEnabled (proc.history().canRedo());
    const auto* cur = proc.history().current();
    const juce::String ht = cur != nullptr ? juce::String (proc.history().cursor() + 1) + "/" + juce::String (proc.history().size()) + "  " + cur->label : juce::String();
    if (historyText.getText() != ht) historyText.setText (ht, juce::dontSendNotification);
    follow.setToggleState (proc.followInput, juce::dontSendNotification);
    const auto gs = proc.grooveStatus();
    if (grooveText.getText() != gs) { grooveText.setText (gs, juce::dontSendNotification); repaint (grooveMap); }
}

// Laid out to the mockup: the panel is the right column, 278 x 672; the tab switch at the top, the seed, history
// and Undo / Redo at the foot, each tab's controls between.
void VariationPanel::paint (juce::Graphics& g)
{
    lvrs::Kit::track (g, { 0.0f, 0.0f, 278.0f, 28.0f }, ui::kFinish);
    for (const auto& [r, t] : heads) heading (g, r, t);
    if (tab == 2 && ! grooveMap.isEmpty())
    {
        // The groove's hits through one bar, in a display window.
        const auto& gr = proc.groove();
        lvrs::Kit::display (g, grooveMap.toFloat(), ui::kFinish);
        if (gr.valid())
        {
            const int n = gr.slots();
            for (int i = 0; i < n; ++i)
            {
                const float x = grooveMap.getX() + 6.0f + (grooveMap.getWidth() - 12.0f) * i / n;
                const float h = (float) gr.onset[(size_t) i] * (grooveMap.getHeight() - 10.0f);
                if (i % GrooveProfile::kSlotsPerBeat == 0) { g.setColour (ui::line); g.drawVerticalLine ((int) x, (float) grooveMap.getY() + 4, (float) grooveMap.getBottom() - 4); }
                if (h > 0.5f) { g.setColour (ui::cool); g.fillRect (x, grooveMap.getBottom() - 5.0f - h, 3.0f, h); }
            }
        }
    }
    heading (g, { 0, 600, 40, 14 }, "Seed");
}

void VariationPanel::resized()
{
    heads.clear();
    for (int i = 0; i < 4; ++i) tabs[(size_t) i].setBounds (juce::Rectangle<float> (2.0f + (float) i * 68.5f, 2.0f, 66.5f, 24.0f).getSmallestIntegerContainer());
    seedLabel.setBounds (40, 594, 150, 26);
    seedLock.setBounds (198, 594, 80, 26);
    history.setBounds (0, 638, 140, 28);
    undo.setBounds (148, 638, 62, 28);
    redo.setBounds (216, 638, 62, 28);
    const auto head = [&] (int y, const char* t) { heads.push_back ({ { 0, y, 278, 14 }, t }); };
    if (tab == 0)
    {
        head (44, "Preservation");
        preservation.placeAt (40.0f, 92.0f);
        head (140, "Mutation");
        int i = 0;
        for (auto* k : { &mTiming, &mVelocity, &mPitch, &mDensity }) k->placeAt (28.0f + (float) (i++) * 68.0f, 178.0f);
        i = 0;
        for (auto* k : { &mStructure, &mSubdivision, &mProbability }) k->placeAt (28.0f + (float) (i++) * 68.0f, 256.0f);
        head (322, "Engines");
        for (int e = 0; e < kNumEngines; ++e) engineChips[e]->setBounds ((e % 2) * 142, 338 + (e / 2) * 30, 136, 24);
        head (434, "Grammars");
        for (int gi = 0; gi < kNumGrammars; ++gi) grammarChips[gi]->setBounds ((gi % 2) * 142, 450 + (gi / 2) * 28, 136, 22);
        return;
    }
    // Pitch, Groove and More: 1.0's arrangement, in the space between the tabs and the seed.
    auto c = juce::Rectangle<int> (0, 44, 278, 536);
    const auto headC = [&] (const char* t) { heads.push_back ({ c.removeFromTop (18), t }); };
    const int w4 = c.getWidth() / 4;
    const auto knobRow = [&] (std::initializer_list<Knob*> ks, juce::Rectangle<int> row) {
        int i = 0;
        for (auto* k : ks) k->placeAt ((float) row.getX() + (float) w4 * ((float) (i++) + 0.5f), (float) row.getY() + 30.0f);
    };
    if (tab == 1)
    {
        auto row = c.removeFromTop (100);
        knobRow ({ &pitchLow, &pitchHigh }, row);
        motion.setBounds (row.withTrimmedLeft (w4 * 2 + 8).withHeight (44));
        headC ("Pitch pool");
        auto buttons = c.removeFromBottom (26);
        const int bw = buttons.getWidth() / 3;
        addPitch.setBounds (buttons.removeFromLeft (bw).reduced (3, 0));
        resetPool.setBounds (buttons.removeFromLeft (bw).reduced (3, 0));
        fromPattern.setBounds (buttons.reduced (3, 0));
        c.removeFromBottom (8);
        pool.setBounds (c);
    }
    else if (tab == 2)
    {
        auto row = c.removeFromTop (30);
        grooveAware.setBounds (row.removeFromLeft (row.getWidth() / 2).reduced (3, 2));
        follow.setBounds (row.reduced (3, 2));
        c.removeFromTop (10);
        row = c.removeFromTop (118);
        grooveStrength.placeAt ((float) row.getX() + 40.0f, (float) row.getY() + 40.0f);
        auto right = row.withTrimmedLeft (100).reduced (0, 4);
        capture.setBounds (right.removeFromTop (26));
        right.removeFromTop (6);
        importMidi.setBounds (right.removeFromTop (26));
        right.removeFromTop (6);
        clearGroove.setBounds (right.removeFromTop (26));
        c.removeFromTop (8);
        headC ("Groove heard");
        grooveMap = c.removeFromTop (48);
        c.removeFromTop (8);
        grooveText.setBounds (c.removeFromTop (80));
    }
    else
    {
        headC ("Euclidean");
        auto row = c.removeFromTop (96);
        knobRow ({ &euclidSteps, &euclidPulses, &euclidRotation }, row);
        c.removeFromTop (6);
        row = c.removeFromTop (44);
        ratchetMax.setBounds (row.removeFromLeft (row.getWidth() / 2).withTrimmedRight (4));
        poly.setBounds (row.withTrimmedLeft (4));
        c.removeFromTop (14);
        headC ("MIDI out and preview");
        row = c.removeFromTop (96);
        knobRow ({ &channel }, row);
        preview.setBounds (row.withTrimmedLeft (w4 + 8).withHeight (44));
        row = c.removeFromTop (26);
        thru.setBounds (row.removeFromLeft (row.getWidth() / 2).withTrimmedRight (3));
        auditionMidi.setBounds (row.withTrimmedLeft (3));
    }
}
} // namespace fm
