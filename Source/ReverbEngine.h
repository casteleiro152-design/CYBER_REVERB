#pragma once
#include <JuceHeader.h>
#include <array>
#include <vector>

// Reverberación estéreo: pre-delay -> difusión -> red de retardos realimentados (FDN 8x8)
// -> filtros pasa altos / pasa bajos -> gate -> mezcla dry/wet.
class ReverbEngine
{
public:
    struct Parameters
    {
        float highPassHz = 120.0f, lowPassHz = 12000.0f;
        bool gateOn = true;
        float thresholdDb = -24.0f, holdMs = 250.0f, releaseMs = 600.0f;
        float preDelayMs = 20.0f, size = 0.75f, decaySeconds = 2.8f, damping = 0.5f, mix = 0.35f;
    };

    void prepare (double newSampleRate, int maximumBlockSize);
    void reset();
    void setParameters (const Parameters& p);
    void process (float* left, float* right, int numSamples);

private:
    static constexpr int numLines = 8;
    static constexpr int numDiffusers = 4;

    struct Ring
    {
        std::vector<float> data;
        int mask = 0, writePos = 0;

        void allocate (int minimumLength);
        void clear();
        void push (float x) noexcept      { data[(size_t) writePos] = x; writePos = (writePos + 1) & mask; }
        float read (int delay) const noexcept { return data[(size_t) ((writePos - delay) & mask)]; }
        float readHermite (float delay) const noexcept;
    };

    void updateControlRate();
    float diffuse (int channel, float x) noexcept;

    double sampleRate = 44100.0;
    Parameters params;

    Ring preDelay[2];
    Ring diffuser[2][numDiffusers];
    int diffuserLength[2][numDiffusers] {};
    Ring lines[numLines];
    std::array<float, numLines> dampState {}, feedbackGain {}, lfoPhase {};
    float dampCoeff = 0.0f;

    juce::dsp::StateVariableTPTFilter<float> highPass, lowPass;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> hpSmooth, lpSmooth, decaySmooth;
    juce::SmoothedValue<float> preDelaySmooth, sizeSmooth, dampSmooth, mixSmooth, gateAmount;

    float keyEnvelope = 0.0f, keyRelease = 0.0f, gatePosition = 0.0f;
    int holdCounter = 0, controlCounter = 0;
};
