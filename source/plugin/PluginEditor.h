#pragma once
// The editor, in the Lever look (graphite; design/fill-maker-mockup.html, George's OK 14 Dec 2026): a 1280 x 820 face
// scaled for 100-200 %. Three columns: GENERATION (left), PATTERN (centre), VARIATION (right); presets along the
// top, the help line along the foot. Keys: G generate, R regenerate, M mutate, Space audition, Cmd+Z / Cmd+Shift+Z.

#include "plugin/Panels.h"
#include "plugin/PatternView.h"

namespace fm
{
// Drag this into Live's arrangement or a clip slot: the fill as a MIDI clip.
class DragHandle final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit DragHandle (FillMakerProcessor& p) : proc (p) { setTooltip ("Drag into Live: drops the fill as a MIDI clip"); setMouseCursor (juce::MouseCursor::DraggingHandCursor); }
    void paint (juce::Graphics&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { dragging = false; repaint(); }

private:
    FillMakerProcessor& proc;
    bool dragging = false;
};

// The help line: the control under the mouse (its name in ochre, then what it does); the window size at its right
// (a menu: 100, 125, 150, 200 %).
class HelpLine final : public juce::Component
{
public:
    void set (const juce::String& name, const juce::String& text);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    std::function<void (int)> onScale;
    int scale = 100;

private:
    juce::String name, text;
};

class FillMakerEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit FillMakerEditor (FillMakerProcessor&);
    ~FillMakerEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    PatternView& patternView() noexcept { return roll; }
    VariationPanel& variationPanel() noexcept { return variation; }
    lvrs::Spotlight& getSpotlight() { return *spotlight; }

private:
    struct Face final : public juce::Component
    {
        explicit Face (FillMakerEditor& e) : ed (e) {}
        void paint (juce::Graphics& g) override { ed.paintFace (g); }
        FillMakerEditor& ed;
    };
    void paintFace (juce::Graphics&);
    void setScale (int percent);
    void updateHelp();
    void timerCallback() override;
    void doMutate();
    void buildPresetMenu();
    void savePresetDialog();
    void fileMenu();

    Look look;
    FillMakerProcessor& proc;
    Face face { *this };
    HelpLine help;
    lvrs::GlassLayer glass;   // over the pattern screen (lever-design S5)
    juce::Component* helpFor = nullptr;
    bool helpShown = false;
    GenerationPanel generation;
    VariationPanel variation;
    PatternView roll;
    juce::ComboBox presets;
    juce::TextButton savePreset { "Save preset" }, prevPreset { "<" }, nextPreset { ">" };
    juce::TextButton audition { "Audition" }, zoomIn { "+" }, zoomOut { "-" }, zoomFit { "Fit" }, exportMidi { "Export MIDI" }, fileButton { "Pattern" };
    Chip loop;
    Menu playMode, phrase;
    DragHandle drag;
    juce::Label structure, status;

    std::unique_ptr<juce::FileChooser> chooser;
    std::vector<juce::File> userPresetFiles;
    juce::String shownPreset;
    std::unique_ptr<lvrs::Spotlight> spotlight;   // shows what Key Map / MIDI Map / automation is moving
};
} // namespace fm
