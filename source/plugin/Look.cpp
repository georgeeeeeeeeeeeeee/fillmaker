#include "plugin/Look.h"

namespace fm
{
juce::Font ui::mono (float size, bool bold) { return lvrs::Type::mono (size, bold ? 500 : 400); }
juce::Font ui::label (float size) { return lvrs::Type::condensed (size, 600, 0.16f); }
juce::Font ui::word (float size) { return lvrs::Type::barlow (size, 500); }

Look::Look() : lvrs::LeverLook (lvrs::Finish::Graphite)
{
    setColour (juce::ResizableWindow::backgroundColourId, juce::Colour (0xff161615));
    setColour (juce::ComboBox::textColourId, ui::text);
    setColour (juce::Label::textColourId, ui::text);
    setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff0f1012));
    setColour (juce::TextEditor::textColourId, ui::text);
    setColour (juce::TextEditor::outlineColourId, ui::line);
    setColour (juce::TextEditor::focusedOutlineColourId, ui::accent);
    setColour (juce::TextEditor::highlightColourId, ui::accent.withAlpha (0.35f));
    setColour (juce::AlertWindow::backgroundColourId, juce::Colour (0xff141517));
    setColour (juce::AlertWindow::textColourId, ui::text);
    setColour (juce::ScrollBar::thumbColourId, ui::line);
    setColour (juce::PopupMenu::headerTextColourId, ui::dim);
}

// The Behaviour slider: the kit's slot cut through the plate (K23) and its graphite thumb; the thumb's centre runs
// the slot's whole length.
void Look::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle style, juce::Slider& s)
{
    if (style != juce::Slider::LinearHorizontal) { LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, pos, 0, 0, style, s); return; }
    const float cy = (float) y + (float) h * 0.5f;
    lvrs::Kit::slot (g, { (float) x, cy - 3.0f, (float) w, 6.0f }, ui::kFinish);
    const auto thumb = juce::Rectangle<float> (pos - 8.0f, cy - 13.0f, 16.0f, 26.0f);
    lvrs::Kit::thumb (g, thumb, ui::kFinish);
    if (s.isMouseButtonDown()) { g.setColour (ui::accent); g.drawRoundedRectangle (thumb.expanded (2.75f), 4.75f, 1.5f); }
    else if (s.isMouseOver()) { g.setColour (juce::Colours::white.withAlpha (0.18f)); g.drawRoundedRectangle (thumb.expanded (2.5f), 4.5f, 1.0f); }
}

void Look::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    const auto style = b.getProperties().getWithDefault ("style", "key").toString();
    const auto r = b.getLocalBounds().toFloat();
    if (style == "tab")
    {   // the switch's raised slider under the chosen tab; the channel is drawn by the panel
        if (b.getToggleState()) lvrs::Kit::slider (g, r, ui::kFinish);
        else if (over) { g.setColour (juce::Colours::white.withAlpha (0.05f)); g.fillRoundedRectangle (r.reduced (2.0f), r.getHeight() * 0.5f); }
        return;
    }
    const bool lamp = style == "lamp" || dynamic_cast<Chip*> (&b) != nullptr;
    // a lamp key stays up (its lamp shows the state); other toggles (Follow MIDI in) go down while on
    const bool pressed = down || (! lamp && b.getToggleState());
    lvrs::Kit::key (g, r, pressed, ui::kFinish);
    if (over && ! pressed && b.isEnabled()) { g.setColour (juce::Colours::white.withAlpha (0.05f)); g.fillRoundedRectangle (r, 3.0f); }
}

void Look::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool over, bool)
{
    const auto style = b.getProperties().getWithDefault ("style", "key").toString();
    const auto r = b.getLocalBounds().toFloat();
    const bool enabled = b.isEnabled();
    if (style == "big")
    {   // Generate: the largest key on the face, its word bright and spaced
        const auto f = lvrs::Type::barlow (19.0f, 600, 0.32f);
        g.setColour (juce::Colour (0xffeceef1).withMultipliedAlpha (enabled ? 1.0f : 0.4f));
        lvrs::text (g, b.getButtonText().toUpperCase(), r.getX(), r.getCentreY() - f.getHeight() * 0.5f, r.getWidth(), f, juce::Justification::centred);
        return;
    }
    const auto f = ui::word ((float) b.getProperties().getWithDefault ("fontSize", 12.5));
    const float top = r.getCentreY() - f.getHeight() * 0.5f;
    if (style == "tab")
    {
        g.setColour (b.getToggleState() ? ui::text : over ? ui::ink : ui::faint);
        lvrs::text (g, b.getButtonText(), r.getX(), top, r.getWidth(), f, juce::Justification::centred);
        return;
    }
    const bool lamp = style == "lamp" || dynamic_cast<Chip*> (&b) != nullptr;
    if (lamp)
    {   // the kit's pinhole lamp (K19) at the left, the word after it; lit = on
        const bool lit = dynamic_cast<Chip*> (&b) != nullptr ? b.getToggleState() : (bool) b.getProperties().getWithDefault ("lit", false);
        const float lx = r.getX() + 13.0f;
        if (lit)
        {
            juce::Path p; p.addEllipse (juce::Rectangle<float> (5.0f, 5.0f).withCentre ({ lx, r.getCentreY() }));
            lvrs::glow (g, p, ui::accent.withAlpha (0.8f), 6);
        }
        lvrs::Kit::lamp (g, lx, r.getCentreY(), lit);
        g.setColour ((lit ? ui::text : ui::ink).withMultipliedAlpha (enabled ? 1.0f : 0.4f));
        lvrs::text (g, b.getButtonText(), lx + 10.0f, top, r.getRight() - lx - 12.0f, f, juce::Justification::left);
        return;
    }
    const bool on = b.getToggleState();
    g.setColour ((on ? ui::accent : over ? ui::text : ui::ink).withMultipliedAlpha (enabled ? 1.0f : 0.4f));
    lvrs::text (g, b.getButtonText(), r.getX() + 2.0f, top, r.getWidth() - 4.0f, f, juce::Justification::centred);
}

// A menu: the kit's display window (K21), the chevron engraved at its right; the words are the box's label.
void Look::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    const auto r = juce::Rectangle<float> ((float) w, (float) h);
    lvrs::Kit::display (g, r, ui::kFinish);
    if (box.isPopupActive()) { g.setColour (ui::accent.withAlpha (0.55f)); g.drawRoundedRectangle (r.reduced (0.5f), 3.0f, 1.0f); }
    juce::Path chevron;
    chevron.startNewSubPath (0.9f, 1.0f); chevron.lineTo (4.5f, 5.0f); chevron.lineTo (8.1f, 1.0f);
    g.setColour (juce::Colour (0xff7c7f85));
    g.strokePath (chevron, juce::PathStrokeType (1.4f), juce::AffineTransform::translation ((float) w - 19.0f, (float) h * 0.5f - 3.0f));
}

void Look::positionComboBoxText (juce::ComboBox& box, juce::Label& l)
{
    l.setBounds (11, 0, box.getWidth() - 32, box.getHeight());
    l.setBorderSize ({});
    l.setFont (getComboBoxFont (box));
}

juce::Label* Look::createSliderTextBox (juce::Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (ui::mono (12.0f));
    l->setColour (juce::Label::textColourId, ui::text);
    l->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    l->setJustificationType (juce::Justification::centred);
    return l;
}

// ---------------------------------------------------------------------------------------------- widgets
Knob::Knob (FillMakerProcessor& p, const juce::String& id, const juce::String& n, const juce::String& tip, juce::Colour, bool b) : name (n), big (b)
{
    setName (n);
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.getProperties().set (lvrs::LeverLook::kKnob, size());
    slider.setRepaintsOnMouseActivity (true);
    slider.setTooltip (tip + " (double-click: default)");
    slider.onValueChange = [this] { repaint(); };
    addAndMakeVisible (slider);
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.state(), id, slider);
    lvrs::Spotlight::tag (*this, id);
    if (auto* q = p.state().getParameter (id)) slider.setDoubleClickReturnValue (true, q->convertFrom0to1 (q->getDefaultValue()));
}

// The component is 100 px wide (side: 280), the knob's body at the top centre, the name and value under it.
void Knob::placeAt (float cx, float cy)
{
    const int b = body();
    const int w = side ? 280 : 100;
    setBounds (juce::roundToInt (cx) - (side ? b / 2 : w / 2), juce::roundToInt (cy) - b / 2, w, side ? b : b / 2 + size() / 2 + 40);
}

void Knob::resized()
{
    const int b = body();
    slider.setBounds (side ? 0 : (getWidth() - b) / 2, 0, b, b);
}

void Knob::paint (juce::Graphics& g)
{
    const int b = body();
    const auto value = slider.getTextFromValue (slider.getValue());
    if (side)
    {
        const float x = (float) b + 4.0f;
        g.setColour (ui::text);
        lvrs::text (g, value, x, (float) b * 0.5f - 22.0f, 200.0f, lvrs::Type::mono (24.0f));
        g.setColour (ui::dim);
        lvrs::text (g, sideLine, x, (float) b * 0.5f + 8.0f, 200.0f, ui::word (11.5f));
        return;
    }
    const float y0 = (float) b * 0.5f + (float) size() * 0.5f + 6.0f;
    const auto f = ui::word (12.5f);
    g.setColour (ui::ink.withMultipliedAlpha (isEnabled() ? 1.0f : 0.5f));
    lvrs::text (g, name, 0.0f, y0, (float) getWidth(), f, juce::Justification::centred);
    g.setColour (ui::text.withMultipliedAlpha (isEnabled() ? 1.0f : 0.5f));
    lvrs::text (g, value, 0.0f, y0 + 16.0f, (float) getWidth(), ui::mono (12.0f), juce::Justification::centred);
}

Menu::Menu (FillMakerProcessor& p, const juce::String& id, const juce::String& n, const juce::String& tip) : name (n)
{
    setName (n);
    if (auto* q = dynamic_cast<juce::AudioParameterChoice*> (p.state().getParameter (id))) box.addItemList (q->choices, 1);
    box.setTooltip (tip);
    addAndMakeVisible (box);
    att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.state(), id, box);
    lvrs::Spotlight::tag (*this, id);
}

void Menu::resized() { box.setBounds (getLocalBounds().withTrimmedTop (16)); }

void Menu::paint (juce::Graphics& g) { lvrs::caption (g, name, 0.0f, 0.0f, ui::kFinish); }

Chip::Chip (FillMakerProcessor& p, const juce::String& id, const juce::String& text, const juce::String& tip, juce::Colour) : juce::TextButton (text)
{
    setName (text);
    setClickingTogglesState (true);
    setTooltip (tip);
    getProperties().set ("style", "lamp");
    att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.state(), id, *this);
    lvrs::Spotlight::tag (*this, id);
}

void heading (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& t)
{
    lvrs::caption (g, t, (float) r.getX(), (float) r.getY(), ui::kFinish);
}

void styleAction (juce::TextButton&, juce::Colour, juce::Colour) {}
} // namespace fm
