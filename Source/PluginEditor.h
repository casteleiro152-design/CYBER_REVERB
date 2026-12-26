#pragma once
#include <JuceHeader.h>
#include <array>
#include "PluginProcessor.h"
#include "UIComponents.h"

class CyberReverbEditor : public juce::AudioProcessorEditor,
                          private juce::Timer
{
public:
    explicit CyberReverbEditor (CyberReverbProcessor&);
    ~CyberReverbEditor() override;

    void resized() override;
    void paint (juce::Graphics&) override;

    static constexpr int designWidth = 1672, designHeight = 941;

private:
    // Lienzo a tamaño de diseño; se escala entero al redimensionar la ventana.
    struct Canvas : public juce::Component
    {
        juce::Image background;
        void paint (juce::Graphics& g) override { g.drawImageAt (background, 0, 0); }
    };

    struct Control
    {
        std::unique_ptr<NeonKnob> knob;
        juce::Label value;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void timerCallback() override;
    void addControl (int index, const char* id, int cx, int cy, float cap, float arc, float width,
                     juce::Colour start, juce::Colour end, int textY, float textSize);
    void showPresetMenu();
    void savePreset();
    void loadPreset();
    void showError (const juce::String& message);

    CyberReverbProcessor& processor;
    NeonLookAndFeel lookAndFeel;
    Canvas canvas;

    std::array<Control, 10> controls;
    GateSwitch gateSwitch;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> gateAttachment;

    PresetBox presetBox;
    HotspotButton previousButton { "Preset anterior" }, nextButton { "Preset siguiente" },
                  saveButton { "Guardar preset" }, loadButton { "Cargar preset" };

    LevelMeter inputMeter, outputMeter;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::TooltipWindow tooltips { this };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CyberReverbEditor)
};
