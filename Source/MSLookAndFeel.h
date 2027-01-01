#pragma once
#include <JuceHeader.h>

// MS Filter's reusable, UI-only graphite control renderer with per-instance accent.
// The parameter attachments and slider geometry remain in PluginEditor.
class MSLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    static constexpr int themeCount=5;
    static juce::Colour themeColour(int index) noexcept
    {
        constexpr juce::uint32 colours[] = {0xffc3afff,0xffb4e3ff,0xffffc078,0xff9ed5b5,0xffd5d8df};
        return juce::Colour(colours[juce::jlimit(0,themeCount-1,index)]);
    }
    static juce::String themeName(int index)
    {
        constexpr const char* names[]={"Lavender","Ice","Amber","Jade","Silver"};
        return names[juce::jlimit(0,themeCount-1,index)];
    }

    juce::Colour accent() const noexcept { return currentAccent; }
    void setAccent(juce::Colour colour)
    {
        currentAccent=colour;
        setColour(juce::Slider::textBoxHighlightColourId,accent().withAlpha(0.35f));
        setColour(juce::TextEditor::focusedOutlineColourId,accent().withAlpha(0.8f));
        setColour(juce::TextEditor::highlightColourId,accent().withAlpha(0.35f));
    }
    static juce::Identifier ringLight() { return juce::Identifier ("msRingLight"); }
    static juce::Identifier valueField() { return juce::Identifier ("msValueField"); }

    MSLookAndFeel()
    {
        setColour (juce::Label::textColourId, juce::Colour (0xffe2e0e8));
        setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xffe7e3ef));
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff17191f));
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (0xff41434e));
        setAccent(themeColour(0));
        setColour (juce::TextEditor::highlightedTextColourId, juce::Colours::white);
    }

    // Round only the slider's own value field. Keep JUCE's original Label
    // (and its editing, focus, keyboard and accessibility behaviour) intact.
    juce::Label* createSliderTextBox (juce::Slider& slider) override
    {
        auto* label = juce::LookAndFeel_V4::createSliderTextBox (slider);
        label->getProperties().set (valueField(), true);
        label->setFont (juce::Font (juce::FontOptions (13.0f)));
        label->setBorderSize (juce::BorderSize<int> (2, 5, 2, 5));
        label->setOpaque (false);
        return label;
    }

    static bool isValueField (const juce::Component* component)
    {
        return component != nullptr
            && (bool) component->getProperties().getWithDefault (valueField(), false);
    }

    void drawLabel (juce::Graphics& g, juce::Label& label) override
    {
        if (! isValueField (&label))
        {
            juce::LookAndFeel_V4::drawLabel (g, label);
            return;
        }
        const auto bounds = label.getLocalBounds().toFloat().reduced (0.5f);
        if (bounds.isEmpty()) return;
        g.setColour (label.findColour (juce::Label::backgroundColourId));
        g.fillRoundedRectangle (bounds, 4.0f);
        if (! label.isBeingEdited())
        {
            g.setColour (label.findColour (juce::Label::textColourId)
                             .withMultipliedAlpha (label.isEnabled() ? 1.0f : 0.5f));
            g.setFont (getLabelFont (label));
            g.drawFittedText (label.getText(),
                              getLabelBorderSize (label).subtractedFrom (label.getLocalBounds()),
                              label.getJustificationType(), 1, label.getMinimumHorizontalScale());
            g.setColour (label.findColour (juce::Label::outlineColourId));
            g.drawRoundedRectangle (bounds, 4.0f, 0.9f);
        }
    }

    // A live, rounded text editor as well: no square corners flashing on
    // click, and the original JUCE editing workflow remains unchanged.
    void fillTextEditorBackground (juce::Graphics& g, int width, int height,
                                   juce::TextEditor& editor) override
    {
        if (! isValueField (editor.getParentComponent()))
        {
            juce::LookAndFeel_V4::fillTextEditorBackground (g, width, height, editor);
            return;
        }
        g.setColour (editor.findColour (juce::TextEditor::backgroundColourId));
        g.fillRoundedRectangle (editor.getLocalBounds().toFloat().reduced (0.5f), 4.0f);
    }

    void drawTextEditorOutline (juce::Graphics& g, int width, int height,
                                juce::TextEditor& editor) override
    {
        if (! isValueField (editor.getParentComponent()))
        {
            juce::LookAndFeel_V4::drawTextEditorOutline (g, width, height, editor);
            return;
        }
        g.setColour (editor.hasKeyboardFocus (true) ? accent()
                          : editor.findColour (juce::TextEditor::outlineColourId));
        g.drawRoundedRectangle (editor.getLocalBounds().toFloat().reduced (0.75f), 4.0f, 1.2f);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float position, float startAngle, float endAngle,
                           juce::Slider& slider) override
    {
        const auto bounds = juce::Rectangle<float> ((float) x, (float) y,
                                                     (float) width, (float) height);
        const auto centre = bounds.getCentre();
        // A little clearance keeps the glow inside the slider's paint area.
        const float r = 0.5f * juce::jmin (bounds.getWidth(), bounds.getHeight()) - 2.5f;
        if (r < 4.0f) return;

        const auto circle = [&] (float radius)
        {
            return juce::Rectangle<float> (radius * 2.0f, radius * 2.0f)
                .withCentre (centre);
        };
        const auto point = [&] (float angle, float radius)
        {
            return centre + juce::Point<float> (std::sin (angle) * radius,
                                                -std::cos (angle) * radius);
        };
        const float angle = startAngle + (endAngle - startAngle) * juce::jlimit (0.0f, 1.0f, position);
        const float light = juce::jlimit (0.0f, 1.0f,
            (float) slider.getProperties().getWithDefault (ringLight(), 1.0f))
            * (slider.isEnabled() ? 1.0f : 0.0f);

        // Recessed socket and softly segmented LED strip.
        g.setColour (juce::Colour (0xff121319));
        g.fillEllipse (circle (r));
        g.setColour (juce::Colour (0xff4a4b57));
        g.drawEllipse (circle (r).reduced (0.4f), 0.7f);

        const float ringRadius = r * 0.87f;
        const float thickness = juce::jlimit (1.3f, 5.0f, r * 0.105f);
        const int count = r < 27.0f ? 23 : (r < 55.0f ? 33 : 39);
        const float step = (endAngle - startAngle) / (float) count;
        const float gap = step * 0.17f;
        for (int i = 0; i < count; ++i)
        {
            const float from = startAngle + (float) i * step + gap * 0.5f;
            const float to = from + step - gap;
            juce::Path segment;
            segment.addCentredArc (centre.x, centre.y, ringRadius, ringRadius,
                                   0.0f, from, to, true);
            const juce::PathStrokeType stroke (thickness, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::butt);
            g.setColour (juce::Colour (0xff383744));
            g.strokePath (segment, stroke);
            // Fade the final segment continuously as a user sweeps the knob.
            // Keep a single lit segment at minimum value, so ON never looks like OFF.
            const float lit = light * juce::jlimit (0.0f, 1.0f,
                1.0f + juce::jlimit (0.0f, 1.0f, position) * (float) (count - 1) - (float) i);
            if (lit > 0.001f)
            {
                g.setColour (accent().withAlpha (0.14f * lit));
                g.strokePath (segment, juce::PathStrokeType (thickness + 2.0f,
                    juce::PathStrokeType::curved, juce::PathStrokeType::butt));
                g.setColour (accent().withAlpha (lit));
                g.strokePath (segment, stroke);
            }
        }

        // Modest depth: shadow, bevel, satin face and a permanent index mark.
        const float faceR = r * 0.69f;
        auto face = circle (faceR);
        g.setColour (juce::Colours::black.withAlpha (0.58f));
        g.fillEllipse (face.expanded (1.0f).translated (0.0f, 1.1f));

        juce::ColourGradient rim (juce::Colour (0xff85848f), centre.x, face.getY(),
                                  juce::Colour (0xff1b1c23), centre.x, face.getBottom(), false);
        g.setGradientFill (rim);
        g.fillEllipse (face);
        auto inner = face.reduced (juce::jlimit (1.0f, 2.0f, r * 0.065f));
        const bool hovered = slider.isMouseOverOrDragging();
        juce::ColourGradient surface (juce::Colour (hovered ? 0xff535462 : 0xff474854),
                                      centre.x, inner.getY(),
                                      juce::Colour (0xff24252e), centre.x, inner.getBottom(), false);
        surface.addColour (0.42, juce::Colour (hovered ? 0xff40414c : 0xff373842));
        g.setGradientFill (surface);
        g.fillEllipse (inner);
        g.setColour (juce::Colours::white.withAlpha (0.07f));
        g.drawEllipse (inner.reduced (0.5f), 0.7f);

        // Index remains readable even with a completely extinguished ring.
        const auto a = point (angle, faceR * 0.48f);
        const auto b = point (angle, faceR * 0.84f);
        g.setColour (juce::Colour (0xff17181e));
        g.drawLine (juce::Line<float> (a.translated (0, 0.7f), b.translated (0, 0.7f)), 2.5f);
        g.setColour (juce::Colour (0xffdedbe6).interpolatedWith (accent(), light * 0.55f));
        g.drawLine (juce::Line<float> (a, b), juce::jlimit (1.4f, 2.5f, r * 0.08f));
    }

    void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float minPos, float maxPos,
                           juce::Slider::SliderStyle style, juce::Slider& slider) override
    {
        if (style != juce::Slider::LinearHorizontal)
        {
            juce::LookAndFeel_V4::drawLinearSlider (g, x, y, width, height,
                                                    sliderPos, minPos, maxPos, style, slider);
            return;
        }
        if (width < 2 || height < 2) return;

        const float left = (float) x;
        const float right = (float) (x + width);
        const float cy = (float) y + (float) height * 0.5f;
        const float pos = juce::jlimit (left, right, sliderPos);
        const float trackH = juce::jmin (6.0f, (float) height * 0.45f);
        const juce::Rectangle<float> track (left, cy - trackH * 0.5f, right - left, trackH);
        g.setColour (juce::Colour (0xff0f1117));
        g.fillRoundedRectangle (track.expanded (0.9f), trackH * 0.5f);
        g.setColour (juce::Colour (0xff363843));
        g.fillRoundedRectangle (track, trackH * 0.5f);

        // Gain faders are bipolar: illuminate from unity (0 dB). Mix fills from the left.
        const bool bipolar = slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0;
        const float origin = bipolar
            ? left + (right - left) * (float) slider.valueToProportionOfLength (0.0)
            : left;
        if (bipolar)
        {
            g.setColour (juce::Colour (0xff9796a3));
            g.drawVerticalLine (juce::roundToInt (origin), cy - trackH * 0.5f - 2.0f,
                                cy + trackH * 0.5f + 2.0f);
        }
        if (std::abs (pos - origin) > 0.2f)
        {
            const juce::Rectangle<float> lit (juce::jmin (origin, pos), track.getY() + 0.7f,
                                              std::abs (pos - origin), trackH - 1.4f);
            g.setColour (accent().withAlpha (slider.isEnabled() ? 0.82f : 0.18f));
            g.fillRoundedRectangle (lit, (trackH - 1.4f) * 0.5f);
        }

        // A small raised metal-like cap, not a flat circular dot.
        const float capW = juce::jmin (12.0f, (float) width);
        const float capH = juce::jmin (16.0f, (float) height);
        auto cap = juce::Rectangle<float> (capW, capH).withCentre ({ pos, cy });
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillRoundedRectangle (cap.translated (0, 1), 3.0f);
        const bool hovered = slider.isMouseOverOrDragging();
        juce::ColourGradient handle (juce::Colour (hovered ? 0xff9997a8 : 0xff797987),
                                     pos, cap.getY(), juce::Colour (0xff363843),
                                     pos, cap.getBottom(), false);
        g.setGradientFill (handle);
        g.fillRoundedRectangle (cap, 3.0f);
        g.setColour (juce::Colour (0xffaaa8b6));
        g.drawRoundedRectangle (cap.reduced (0.45f), 2.6f, 0.8f);
        g.setColour (accent());
        g.drawVerticalLine (juce::roundToInt (pos), cap.getY() + 3.5f, cap.getBottom() - 3.5f);
    }

    juce::Font getTextButtonFont (juce::TextButton&, int height) override
    {
        return juce::Font (juce::FontOptions (juce::jlimit (11.0f, 13.0f, height * 0.47f),
                                             juce::Font::bold));
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                               const juce::Colour&, bool highlighted, bool pressed) override
    {
        const bool selected = button.getToggleState();
        const auto rect = button.getLocalBounds().toFloat().reduced (0.8f);
        if (rect.isEmpty()) return;
        const float round = 4.0f;
        auto face = rect.withTrimmedBottom (1.0f).translated (0.0f, pressed ? 0.7f : 0.0f);
        auto top = selected ? juce::Colour(0xff30303a).interpolatedWith(accent(),0.44f)
                            : juce::Colour(0xff41424e);
        auto bottom = selected ? juce::Colour(0xff272530).interpolatedWith(accent(),0.25f)
                               : juce::Colour(0xff25262f);
        if (highlighted) { top = top.brighter (0.12f); bottom = bottom.brighter (0.08f); }
        if (pressed) { top = top.darker (0.15f); bottom = bottom.darker (0.12f); }
        const float alpha = button.isEnabled() ? 1.0f : 0.45f;

        g.setColour (juce::Colours::black.withAlpha (0.5f * alpha));
        g.fillRoundedRectangle (rect, round);
        g.setGradientFill (juce::ColourGradient (top.withAlpha (alpha), face.getX(), face.getY(),
            bottom.withAlpha (alpha), face.getX(), face.getBottom(), false));
        g.fillRoundedRectangle (face, round);
        g.setColour ((selected ? accent().withAlpha (0.75f) : juce::Colour (0xff62636f))
                         .withMultipliedAlpha (alpha));
        g.drawRoundedRectangle (face.reduced (0.45f), round - 0.4f, 0.8f);
        if (button.hasKeyboardFocus (true))
        {
            g.setColour (accent().withAlpha (0.9f * alpha));
            g.drawRoundedRectangle (face.reduced (2.0f), 2.5f, 0.8f);
        }
    }
private:
    juce::Colour currentAccent {themeColour(0)};
};
