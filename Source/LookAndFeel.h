#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace nv::ui
{
namespace col
{
    const juce::Colour bg        { 0xff0b0a10 };
    const juce::Colour header    { 0xff0e0c14 };
    const juce::Colour panel     { 0xff14111c };
    const juce::Colour panelHi   { 0xff1f1830 };
    const juce::Colour border    { 0xff2a2238 };
    const juce::Colour borderDim { 0xff221b2e };
    const juce::Colour text      { 0xffede9fe };
    const juce::Colour muted     { 0xffa39bb8 };
    const juce::Colour helpText  { 0xffc9c2da };
    const juce::Colour accent    { 0xff8b5cf6 };
    const juce::Colour accentLt  { 0xffc4b5fd };
    const juce::Colour amber     { 0xfffbbf24 };
    const juce::Colour green     { 0xff4ade80 };
}

inline juce::Font sans (float h, bool bold = false)
{
    return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain));
}
inline juce::Font mono (float h)
{
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), h, juce::Font::plain));
}

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel()
    {
        setColour (juce::ResizableWindow::backgroundColourId, col::bg);
        setColour (juce::TextButton::buttonColourId, col::panel);
        setColour (juce::TextButton::buttonOnColourId, col::accent);
        setColour (juce::TextButton::textColourOffId, col::text);
        setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        setColour (juce::ComboBox::outlineColourId, col::border);
        setColour (juce::TooltipWindow::backgroundColourId, col::panelHi);
        setColour (juce::TooltipWindow::textColourId, col::text);
        setColour (juce::TooltipWindow::outlineColourId, col::border);
        setColour (juce::Slider::rotarySliderFillColourId, col::accent);
        setColour (juce::ComboBox::backgroundColourId, col::bg);
        setColour (juce::ComboBox::textColourId, col::text);
        setColour (juce::ComboBox::arrowColourId, col::muted);
        setColour (juce::ComboBox::focusedOutlineColourId, col::accent);
        setColour (juce::PopupMenu::backgroundColourId, col::panel);
        setColour (juce::PopupMenu::textColourId, col::text);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, col::accent.withAlpha (0.35f));
        setColour (juce::PopupMenu::highlightedTextColourId, col::text);
        setColour (juce::TextEditor::backgroundColourId, col::bg);
        setColour (juce::TextEditor::textColourId, col::text);
        setColour (juce::TextEditor::outlineColourId, col::border);
        setColour (juce::TextEditor::focusedOutlineColourId, col::accent);
        setColour (juce::CaretComponent::caretColourId, col::accentLt);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider& s) override
    {
        auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (2.0f);
        const float size = std::min (b.getWidth(), b.getHeight());
        const float stroke = juce::jmax (3.0f, size * 0.085f);
        auto c = b.getCentre();
        const float radius = size * 0.5f - stroke * 0.5f;

        g.setColour (s.isColourSpecified (juce::Slider::backgroundColourId) ? s.findColour (juce::Slider::backgroundColourId) : col::bg);
        g.fillEllipse (c.x - radius, c.y - radius, radius * 2, radius * 2);

        juce::Path track;
        track.addCentredArc (c.x, c.y, radius, radius, 0, startAngle, endAngle, true);
        g.setColour (col::border);
        g.strokePath (track, juce::PathStrokeType (stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const auto fill = s.findColour (juce::Slider::rotarySliderFillColourId).withMultipliedAlpha (s.isEnabled() ? 1.0f : 0.4f);
        const float angle = startAngle + pos * (endAngle - startAngle);
        if (pos > 0.002f)
        {
            juce::Path v;
            v.addCentredArc (c.x, c.y, radius, radius, 0, startAngle, angle, true);
            g.setColour (fill);
            g.strokePath (v, juce::PathStrokeType (stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        // pointer dot
        const float pr = radius - stroke * 1.6f;
        const juce::Point<float> p (c.x + pr * std::sin (angle), c.y - pr * std::cos (angle));
        g.setColour (col::text);
        g.fillEllipse (p.x - stroke * 0.45f, p.y - stroke * 0.45f, stroke * 0.9f, stroke * 0.9f);
    }

    void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float sliderPos, float, float,
                           juce::Slider::SliderStyle, juce::Slider& s) override
    {
        auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
        const float cy = b.getCentreY();
        g.setColour (col::borderDim);
        g.fillRoundedRectangle (b.getX(), cy - 3, b.getWidth(), 6, 3);
        g.setColour (s.findColour (juce::Slider::rotarySliderFillColourId));
        g.fillRoundedRectangle (b.getX(), cy - 3, sliderPos - b.getX(), 6, 3);
        g.setColour (col::text);
        g.fillEllipse (sliderPos - 9, cy - 9, 18, 18);
        g.setColour (s.findColour (juce::Slider::rotarySliderFillColourId));
        g.drawEllipse (sliderPos - 7.5f, cy - 7.5f, 15, 15, 3.0f);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        const bool on = b.getToggleState();
        const auto style = b.getProperties()["style"].toString();
        juce::Colour fill = on ? b.findColour (juce::TextButton::buttonOnColourId) : b.findColour (juce::TextButton::buttonColourId);
        if (style == "ghost" && ! on) fill = juce::Colours::transparentBlack;
        if (style == "solid") fill = b.findColour (juce::TextButton::buttonColourId);
        if (style == "soft" && on) fill = col::accent.withAlpha (0.22f);
        if (over) fill = fill == juce::Colours::transparentBlack ? col::panelHi : fill.brighter (0.08f);
        if (down) fill = fill.darker (0.1f);
        g.setColour (fill);
        g.fillRoundedRectangle (r, 7.0f);
        const bool outline = style == "outline" || style == "soft" || (style.isEmpty() && ! on);
        if (outline)
        {
            g.setColour ((style == "outline" || (style == "soft" && on)) ? col::accent : col::border);
            g.drawRoundedRectangle (r, 7.0f, 1.0f);
        }
    }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override
    {
        auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
        g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle (r, 7.0f);
        g.setColour (box.hasKeyboardFocus (false) ? col::accent : col::border);
        g.drawRoundedRectangle (r, 7.0f, 1.0f);
        juce::Path arrow;
        const float ax = (float) w - 18, ay = (float) h * 0.5f;
        arrow.startNewSubPath (ax - 4, ay - 2); arrow.lineTo (ax, ay + 2); arrow.lineTo (ax + 4, ay - 2);
        g.setColour (col::muted);
        g.strokePath (arrow, juce::PathStrokeType (1.5f));
    }

    void drawScrollbar (juce::Graphics& g, juce::ScrollBar&, int x, int y, int w, int h, bool vertical,
                        int thumbStart, int thumbSize, bool over, bool down) override
    {
        auto track = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (vertical ? 2.0f : 0.0f, vertical ? 0.0f : 2.0f);
        g.setColour (col::borderDim);
        g.fillRoundedRectangle (track, 2.0f);
        auto thumb = vertical ? juce::Rectangle<float> (track.getX(), (float) thumbStart, track.getWidth(), (float) thumbSize)
                              : juce::Rectangle<float> ((float) thumbStart, track.getY(), (float) thumbSize, track.getHeight());
        g.setColour ((over || down) ? col::accentLt : col::accent.withAlpha (0.75f));
        g.fillRoundedRectangle (thumb, 2.0f);
    }
    int getMinimumScrollbarThumbSize (juce::ScrollBar&) override { return 40; }

    juce::Font getComboBoxFont (juce::ComboBox&) override { return sans (13.0f); }
    juce::Font getPopupMenuFont() override { return sans (13.0f); }

    juce::Font getTextButtonFont (juce::TextButton& b, int) override
    {
        return sans ((float) b.getProperties().getWithDefault ("fontSize", 13.0), (bool) b.getProperties()["bold"]);
    }

    // ToggleButton = small power switch
    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool, bool) override
    {
        auto r = b.getLocalBounds().toFloat().withSizeKeepingCentre (30, 17);
        const bool on = b.getToggleState();
        g.setColour (on ? col::accent : col::border);
        g.fillRoundedRectangle (r, 8.5f);
        const float kx = on ? r.getRight() - 14 : r.getX() + 3;
        g.setColour (juce::Colours::white);
        g.fillEllipse (kx, r.getY() + 3, 11, 11);
    }
};
} // namespace nv::ui
