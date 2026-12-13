#pragma once
// The look: the Lever family's graphite face (lever-design, 14 Dec 2026, George's OK on the mockup design/
// fill-maker-mockup.html). The rendered kit parts (lvrs::Kit) for keys, switches, windows, slot and thumb; knob
// bodies with drawn pointers (lvrs::LeverLook); the palette's colours: ochre for state and selection only, mint for
// the notes (data), pale words, mono values.

#include "plugin/PluginProcessor.h"
#include "plugin/Spotlight.h"

#include "LeverLook.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace fm
{
namespace ui
{
// The old names, now in the Lever palette (graphite). accent is ochre (state, selection, the Mutate region);
// cool is mint (the notes); bg is the OLED's black, drawn only where something must be knocked out.
const juce::Colour bg (0xff050506), panel (0x08ffffff), raised (0xff1c1d20), line (0xff2a2c30), text (0xffe4e6ea),
    dim (0xff8e939a), faint (0xff5d6168), accent (0xffd39a3f), cool (0xff84c7a8), warn (0xffd39a3f), selection (0xffffffff),
    ink (0xffc9ccd1);
inline constexpr auto kFinish = lvrs::Finish::Graphite;
juce::Font mono (float size, bool bold = false);
juce::Font label (float size = 10.5f);   // an engraved caption's font (Barlow Condensed, spaced)
juce::Font word (float size = 12.5f);    // a control's name (Barlow)
}

// Button styles (TextButton property "style"): "key" (default), "big" (Generate), "tab" (a segment of the tab
// switch), "lamp" (a key with a lamp; lit = property "lit", or the toggle state for a Chip).
class Look final : public lvrs::LeverLook
{
public:
    Look();
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos, juce::Slider::SliderStyle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return ui::mono (12.5f); }
    juce::Label* createSliderTextBox (juce::Slider&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
};

// A knob: the body (36 or 56 px knob), its name below, its value below that (double-click resets). With
// side = true (Preservation) the value is large, to the knob's right, with a line under it.
class Knob final : public juce::Component
{
public:
    Knob (FillMakerProcessor&, const juce::String& paramId, const juce::String& name, const juce::String& tip, juce::Colour = ui::cool, bool big = false);
    void resized() override;
    void paint (juce::Graphics&) override;
    void placeAt (float cx, float cy);   // the knob's centre, in the parent's coordinates
    void setSide (const juce::String& line) { side = true; sideLine = line; }
    juce::Slider slider;

private:
    juce::String name;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    bool big, side = false;
    juce::String sideLine;
    int size() const noexcept { return big ? 56 : 36; }
    int body() const noexcept { return (int) lvrs::LeverLook::bodySize (size()); }
};

// A menu tied to a choice (or int) parameter: its engraved caption, then the kit's display window.
class Menu final : public juce::Component
{
public:
    Menu (FillMakerProcessor&, const juce::String& paramId, const juce::String& name, const juce::String& tip);
    void resized() override;
    void paint (juce::Graphics&) override;
    juce::ComboBox box;

private:
    juce::String name;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att;
};

// A toggle tied to a bool parameter: a key with a lamp, lit while on.
class Chip final : public juce::TextButton
{
public:
    Chip (FillMakerProcessor&, const juce::String& paramId, const juce::String& text, const juce::String& tip, juce::Colour on = ui::cool);

private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> att;
};

void heading (juce::Graphics&, juce::Rectangle<int>, const juce::String&);   // an engraved caption at r's top left
void styleAction (juce::TextButton&, juce::Colour fill, juce::Colour textColour);   // kept for callers; the kit draws keys
} // namespace fm
