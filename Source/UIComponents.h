#pragma once
#include <JuceHeader.h>
#include <array>

// Todas las medidas están en píxeles del diseño original (1672 x 941).

class NeonLookAndFeel : public juce::LookAndFeel_V4
{
public:
    NeonLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height, float position,
                           float startAngle, float endAngle, juce::Slider&) override;
    juce::Font getPopupMenuFont() override;
};

class NeonKnob : public juce::Slider
{
public:
    NeonKnob (float capRadiusIn, float arcRadiusIn, float arcWidthIn, juce::Colour start, juce::Colour end);
    bool hitTest (int x, int y) override;

    const float capRadius, arcRadius, arcWidth;
    const juce::Colour arcStart, arcEnd;
};

// Zona pulsable sobre un botón ya dibujado en el fondo.
class HotspotButton : public juce::Button
{
public:
    explicit HotspotButton (const juce::String& name);
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
};

class GateSwitch : public juce::Button
{
public:
    GateSwitch();
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
};

class PresetBox : public juce::Button
{
public:
    PresetBox();
    void setPresetName (const juce::String& newName);
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;

private:
    juce::String presetName;
};

class LevelMeter : public juce::Component
{
public:
    LevelMeter() { setInterceptsMouseClicks (false, false); }
    void push (float leftPeak, float rightPeak);
    void paint (juce::Graphics&) override;

private:
    std::array<float, 2> levelDb { -100.0f, -100.0f };
};
