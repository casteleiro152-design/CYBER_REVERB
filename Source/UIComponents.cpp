#include "UIComponents.h"

NeonLookAndFeel::NeonLookAndFeel()
{
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff120a2a));
    setColour (juce::PopupMenu::textColourId, juce::Colour (0xffd9ccff));
    setColour (juce::PopupMenu::headerTextColourId, juce::Colour (0xff4fe8ff));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff6b1fb8));
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
}

juce::Font NeonLookAndFeel::getPopupMenuFont()
{
    return juce::Font (juce::FontOptions (16.0f, juce::Font::bold));
}

void NeonLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float position,
                                        float startAngle, float endAngle, juce::Slider& slider)
{
    auto* knob = dynamic_cast<NeonKnob*> (&slider);
    if (knob == nullptr)
        return;

    const juce::Point<float> centre ((float) x + (float) width * 0.5f, (float) y + (float) height * 0.5f);
    const float angle = startAngle + position * (endAngle - startAngle);
    const float radius = knob->arcRadius;

    if (position > 0.001f)
    {
        juce::Path arc;
        arc.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, startAngle, angle, true);

        const auto stroke = [&] (float w, juce::Colour c)
        {
            g.setColour (c);
            g.strokePath (arc, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
        };

        // Resplandor en capas y núcleo luminoso
        for (int i = 4; i >= 1; --i)
            stroke (knob->arcWidth + (float) i * 3.5f, knob->arcEnd.withAlpha (0.07f));

        g.setGradientFill (juce::ColourGradient (knob->arcStart, centre.x - radius, centre.y,
                                                 knob->arcEnd, centre.x + radius, centre.y, false));
        g.strokePath (arc, juce::PathStrokeType (knob->arcWidth));
        stroke (knob->arcWidth * 0.3f, juce::Colours::white.withAlpha (0.35f));
    }

    if (knob->getProperties().contains ("noPointer"))
        return;

    const float cap = knob->capRadius;
    const auto inner = centre.getPointOnCircumference (cap * 0.42f, angle);
    const auto outer = centre.getPointOnCircumference (cap * 0.97f, angle);

    g.setColour (knob->arcEnd.withAlpha (0.25f));
    g.drawLine ({ inner, outer }, cap * 0.18f);
    g.setColour (juce::Colour (0xfff6f2ff));
    g.drawLine ({ inner, outer }, juce::jmax (4.0f, cap * 0.085f));
}

NeonKnob::NeonKnob (float capRadiusIn, float arcRadiusIn, float arcWidthIn, juce::Colour start, juce::Colour end)
    : juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox),
      capRadius (capRadiusIn), arcRadius (arcRadiusIn), arcWidth (arcWidthIn), arcStart (start), arcEnd (end)
{
    setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    setMouseDragSensitivity (220);
    setScrollWheelEnabled (true);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

bool NeonKnob::hitTest (int x, int y)
{
    return getLocalBounds().toFloat().getCentre().getDistanceFrom ({ (float) x, (float) y }) <= arcRadius + 10.0f;
}

HotspotButton::HotspotButton (const juce::String& name) : juce::Button (name)
{
    setTooltip (name);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void HotspotButton::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    if (highlighted || down)
    {
        g.setColour (juce::Colour (0xff4fb8ff).withAlpha (down ? 0.3f : 0.14f));
        g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (2.0f), 8.0f);
    }
}

GateSwitch::GateSwitch() : juce::Button ("Gate Reverb ON/OFF")
{
    setClickingTogglesState (true);
    setTooltip (getName());
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void GateSwitch::paintButton (juce::Graphics& g, bool highlighted, bool)
{
    const bool on = getToggleState();
    const auto track = getLocalBounds().toFloat().reduced (5.0f, 5.0f);
    const float r = track.getHeight() * 0.5f;
    const juce::Colour pink (0xffff6bf0);

    if (on)
    {
        for (int i = 4; i >= 1; --i)
        {
            g.setColour (pink.withAlpha (0.07f));
            g.fillRoundedRectangle (track.expanded ((float) i * 1.4f), r + (float) i * 1.4f);
        }
    }

    g.setColour (on ? juce::Colour (0xffffc4fb) : juce::Colour (0xff1b1238));
    g.fillRoundedRectangle (track, r);
    g.setColour (on ? pink : juce::Colour (0xff6a5a9c).brighter (highlighted ? 0.4f : 0.0f));
    g.drawRoundedRectangle (track, r, 2.0f);

    const float d = track.getHeight() - 4.0f;
    const float knobX = on ? track.getRight() - d - 2.0f : track.getX() + 2.0f;
    g.setColour (on ? juce::Colour (0xff4a1670) : juce::Colour (0xff8a7bbd));
    g.fillEllipse (knobX, track.getY() + 2.0f, d, d);
}

PresetBox::PresetBox() : juce::Button ("Preset")
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void PresetBox::setPresetName (const juce::String& newName)
{
    if (presetName != newName)
    {
        presetName = newName;
        repaint();
    }
}

void PresetBox::paintButton (juce::Graphics& g, bool highlighted, bool)
{
    g.setColour (highlighted ? juce::Colours::white : juce::Colour (0xffe6e0ff));
    g.setFont (juce::Font (juce::FontOptions (27.0f, juce::Font::bold)));
    g.drawFittedText (presetName, getLocalBounds().withTrimmedLeft (16).withTrimmedRight (48),
                      juce::Justification::centredLeft, 1, 0.7f);
}

void LevelMeter::push (float leftPeak, float rightPeak)
{
    const float peaks[2] { leftPeak, rightPeak };

    for (int ch = 0; ch < 2; ++ch)
    {
        const float db = juce::Decibels::gainToDecibels (peaks[ch], -100.0f);
        levelDb[(size_t) ch] = juce::jmax (db, levelDb[(size_t) ch] - 1.2f);   // caída ~36 dB/s
    }

    repaint();
}

void LevelMeter::paint (juce::Graphics& g)
{
    // El componente cubre las dos columnas: 73 x 217 px de diseño.
    constexpr int segments = 27;
    const float columnX[2] { 1.0f, (float) getWidth() - 21.0f };

    for (int ch = 0; ch < 2; ++ch)
    {
        const int lit = juce::roundToInt (juce::jlimit (0.0f, 1.0f, (levelDb[(size_t) ch] + 54.0f) / 54.0f) * segments);

        for (int i = 0; i < lit; ++i)
        {
            const float t = (float) i / (float) (segments - 1);
            auto colour = t < 0.55f ? juce::Colour (0xff12eaff).interpolatedWith (juce::Colour (0xff3f7bff), t / 0.55f)
                                    : juce::Colour (0xff3f7bff).interpolatedWith (juce::Colour (0xffc04bff), (t - 0.55f) / 0.45f);
            if (i >= segments - 2)
                colour = juce::Colour (0xffff3d8b);

            const juce::Rectangle<float> segment (columnX[ch], (float) (getHeight() - 5 - i * 8), 20.0f, 5.0f);
            g.setColour (colour.withAlpha (0.18f));
            g.fillRect (segment.expanded (3.0f, 1.5f));
            g.setColour (colour);
            g.fillRect (segment);
        }
    }
}
