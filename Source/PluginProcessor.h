#pragma once
#include <JuceHeader.h>
#include <array>
#include <atomic>
#include "Parameters.h"
#include "PresetManager.h"
#include "ReverbEngine.h"

class CyberReverbProcessor : public juce::AudioProcessor
{
public:
    CyberReverbProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;
    using juce::AudioProcessor::processBlockBypassed;
    void reset() override { engine.reset(); }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                      { return true; }

    const juce::String getName() const override          { return JucePlugin_Name; }
    bool acceptsMidi() const override                    { return false; }
    bool producesMidi() const override                   { return false; }
    double getTailLengthSeconds() const override;
    int getNumPrograms() override                        { return 1; }
    int getCurrentProgram() override                     { return 0; }
    void setCurrentProgram (int) override                {}
    const juce::String getProgramName (int) override     { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Devuelve el pico acumulado desde la última lectura (para los medidores).
    float takeInputPeak (int channel)   { return inputPeak[(size_t) channel].exchange (0.0f); }
    float takeOutputPeak (int channel)  { return outputPeak[(size_t) channel].exchange (0.0f); }

    juce::AudioProcessorValueTreeState parameters;
    PresetManager presets;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    ReverbEngine::Parameters readParameters() const;

    ReverbEngine engine;
    std::array<std::atomic<float>*, 11> raw {};
    std::array<std::atomic<float>, 2> inputPeak { { { 0.0f }, { 0.0f } } }, outputPeak { { { 0.0f }, { 0.0f } } };
    juce::AudioBuffer<float> monoScratch;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CyberReverbProcessor)
};
