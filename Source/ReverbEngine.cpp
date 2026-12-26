#include "ReverbEngine.h"

namespace
{
    constexpr float lineMs[8] { 29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 59.9f, 67.7f, 73.1f };
    constexpr float diffuserMs[2][4] { { 4.77f, 3.59f, 12.73f, 9.31f }, { 5.11f, 3.29f, 11.87f, 9.97f } };
    constexpr float diffuserGain[4] { 0.70f, 0.70f, 0.625f, 0.625f };
    constexpr float leftSigns[8]  { 1, -1, 1, -1, 1, -1, 1, -1 };
    constexpr float rightSigns[8] { 1, 1, -1, -1, 1, 1, -1, -1 };
    constexpr int controlInterval = 16;

    float scaleForSize (float size) { return 0.3f + 0.9f * size; }
}

void ReverbEngine::Ring::allocate (int minimumLength)
{
    const int length = juce::nextPowerOfTwo (minimumLength + 4);
    data.assign ((size_t) length, 0.0f);
    mask = length - 1;
    writePos = 0;
}

void ReverbEngine::Ring::clear() { std::fill (data.begin(), data.end(), 0.0f); }

float ReverbEngine::Ring::readHermite (float delay) const noexcept
{
    const int whole = (int) delay;
    const float t = delay - (float) whole;
    const float ym1 = read (whole - 1), y0 = read (whole), y1 = read (whole + 1), y2 = read (whole + 2);
    const float c1 = 0.5f * (y1 - ym1);
    const float c2 = ym1 - 2.5f * y0 + 2.0f * y1 - 0.5f * y2;
    const float c3 = 0.5f * (y2 - ym1) + 1.5f * (y0 - y1);
    return ((c3 * t + c2) * t + c1) * t + y0;
}

void ReverbEngine::prepare (double newSampleRate, int maximumBlockSize)
{
    sampleRate = newSampleRate;
    const auto toSamples = [this] (float ms) { return (int) std::ceil (ms * 0.001 * sampleRate); };

    for (auto& line : preDelay)
        line.allocate (toSamples (210.0f));

    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < numDiffusers; ++i)
        {
            diffuserLength[ch][i] = juce::jmax (1, toSamples (diffuserMs[ch][i]));
            diffuser[ch][i].allocate (diffuserLength[ch][i]);
        }

    for (int i = 0; i < numLines; ++i)
        lines[i].allocate (toSamples (lineMs[i] * 1.2f + 2.0f));

    const juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) juce::jmax (1, maximumBlockSize), 2 };
    highPass.prepare (spec);
    lowPass.prepare (spec);
    highPass.setType (juce::dsp::StateVariableTPTFilterType::highpass);
    lowPass.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    highPass.setResonance (0.7071f);
    lowPass.setResonance (0.7071f);

    hpSmooth.reset (sampleRate, 0.05);
    lpSmooth.reset (sampleRate, 0.05);
    decaySmooth.reset (sampleRate, 0.1);
    preDelaySmooth.reset (sampleRate, 0.15);
    sizeSmooth.reset (sampleRate, 0.35);
    dampSmooth.reset (sampleRate, 0.05);
    mixSmooth.reset (sampleRate, 0.03);
    gateAmount.reset (sampleRate, 0.02);

    keyRelease = std::exp (-1.0f / (float) (0.010 * sampleRate));

    setParameters (params);
    reset();
}

void ReverbEngine::reset()
{
    for (auto& line : preDelay) line.clear();
    for (auto& channel : diffuser)
        for (auto& d : channel) d.clear();
    for (auto& line : lines) line.clear();

    dampState.fill (0.0f);
    for (int i = 0; i < numLines; ++i)
        lfoPhase[(size_t) i] = (float) i / (float) numLines;

    highPass.reset();
    lowPass.reset();

    hpSmooth.setCurrentAndTargetValue (hpSmooth.getTargetValue());
    lpSmooth.setCurrentAndTargetValue (lpSmooth.getTargetValue());
    decaySmooth.setCurrentAndTargetValue (decaySmooth.getTargetValue());
    preDelaySmooth.setCurrentAndTargetValue (preDelaySmooth.getTargetValue());
    sizeSmooth.setCurrentAndTargetValue (sizeSmooth.getTargetValue());
    dampSmooth.setCurrentAndTargetValue (dampSmooth.getTargetValue());
    mixSmooth.setCurrentAndTargetValue (mixSmooth.getTargetValue());
    gateAmount.setCurrentAndTargetValue (gateAmount.getTargetValue());

    keyEnvelope = gatePosition = 0.0f;
    holdCounter = controlCounter = 0;
    updateControlRate();
}

void ReverbEngine::setParameters (const Parameters& p)
{
    params = p;
    const float nyquistLimit = (float) sampleRate * 0.45f;
    hpSmooth.setTargetValue (juce::jlimit (10.0f, nyquistLimit, p.highPassHz));
    lpSmooth.setTargetValue (juce::jlimit (200.0f, nyquistLimit, p.lowPassHz));
    decaySmooth.setTargetValue (juce::jmax (0.1f, p.decaySeconds));
    preDelaySmooth.setTargetValue ((float) (juce::jlimit (0.0f, 200.0f, p.preDelayMs) * 0.001 * sampleRate));
    sizeSmooth.setTargetValue (juce::jlimit (0.0f, 1.0f, p.size));
    dampSmooth.setTargetValue (juce::jlimit (0.0f, 1.0f, p.damping));
    mixSmooth.setTargetValue (juce::jlimit (0.0f, 1.0f, p.mix));
    gateAmount.setTargetValue (p.gateOn ? 1.0f : 0.0f);
}

void ReverbEngine::updateControlRate()
{
    highPass.setCutoffFrequency (hpSmooth.getCurrentValue());
    lowPass.setCutoffFrequency (lpSmooth.getCurrentValue());

    const float scale = scaleForSize (sizeSmooth.getCurrentValue());
    const float rt60 = decaySmooth.getCurrentValue();

    // Ganancia por línea para que la cola caiga 60 dB en "rt60" segundos.
    for (int i = 0; i < numLines; ++i)
        feedbackGain[(size_t) i] = std::pow (10.0f, -3.0f * (lineMs[i] * scale * 0.001f) / rt60);

    const float cutoff = juce::jmin (18000.0f * std::pow (1500.0f / 18000.0f, dampSmooth.getCurrentValue()),
                                     (float) sampleRate * 0.45f);
    dampCoeff = std::exp (-juce::MathConstants<float>::twoPi * cutoff / (float) sampleRate);
}

float ReverbEngine::diffuse (int channel, float x) noexcept
{
    for (int i = 0; i < numDiffusers; ++i)
    {
        auto& ring = diffuser[channel][i];
        const float delayed = ring.read (diffuserLength[channel][i]);
        const float v = x + diffuserGain[i] * delayed;
        ring.push (v);
        x = delayed - diffuserGain[i] * v;
    }
    return x;
}

void ReverbEngine::process (float* left, float* right, int numSamples)
{
    const float threshold = juce::Decibels::decibelsToGain (params.thresholdDb);
    const int holdSamples = (int) (params.holdMs * 0.001 * sampleRate);
    const float attackStep = 1.0f / (float) (0.001 * sampleRate);
    const float releaseStep = 1.0f / (float) juce::jmax (1.0, params.releaseMs * 0.001 * sampleRate);
    const float msToSamples = (float) (sampleRate * 0.001);

    for (int n = 0; n < numSamples; ++n)
    {
        const float dryL = left[n];
        const float dryR = right[n];

        hpSmooth.getNextValue();
        lpSmooth.getNextValue();
        decaySmooth.getNextValue();
        dampSmooth.getNextValue();
        const float size = sizeSmooth.getNextValue();

        if (--controlCounter <= 0)
        {
            controlCounter = controlInterval;
            updateControlRate();
        }

        // Pre-delay
        preDelay[0].push (dryL);
        preDelay[1].push (dryR);
        const float pd = preDelaySmooth.getNextValue() + 2.0f;
        const float delayedL = preDelay[0].readHermite (pd);
        const float delayedR = preDelay[1].readHermite (pd);

        const float inL = diffuse (0, delayedL);
        const float inR = diffuse (1, delayedR);

        // FDN con modulación suave para evitar resonancias metálicas
        const float scale = scaleForSize (size);
        std::array<float, numLines> y;
        float sum = 0.0f;

        for (int i = 0; i < numLines; ++i)
        {
            auto& phase = lfoPhase[(size_t) i];
            phase += (0.11f + 0.07f * (float) i) / (float) sampleRate;
            if (phase >= 1.0f) phase -= 1.0f;

            const float triangle = 4.0f * std::abs (phase - 0.5f) - 1.0f;
            const float delay = (lineMs[i] * scale + 0.12f * triangle) * msToSamples;

            const float out = lines[i].readHermite (delay);
            auto& state = dampState[(size_t) i];
            state = out + dampCoeff * (state - out);
            y[(size_t) i] = state * feedbackGain[(size_t) i];
            sum += y[(size_t) i];
        }

        // Matriz de Householder (unitaria): mezcla todas las líneas sin ganar energía.
        const float common = sum * (2.0f / (float) numLines);
        float wetL = 0.0f, wetR = 0.0f;

        for (int i = 0; i < numLines; ++i)
        {
            const float injected = ((i & 1) == 0 ? inL : inR) * 0.5f;
            const float fed = y[(size_t) i] - common + injected;
            wetL += leftSigns[i] * y[(size_t) i];
            wetR += rightSigns[i] * y[(size_t) i];
            lines[i].push (std::abs (fed) < 1.0e-15f ? 0.0f : fed);
        }

        // Primeras reflexiones difusas + cola
        wetL = 1.0f * wetL + 0.6f * inL;
        wetR = 1.0f * wetR + 0.6f * inR;

        wetL = lowPass.processSample (0, highPass.processSample (0, wetL));
        wetR = lowPass.processSample (1, highPass.processSample (1, wetR));

        // Gate: la señal que entra en la reverb (tras el pre-delay) actúa como disparador.
        const float level = juce::jmax (std::abs (delayedL), std::abs (delayedR));
        keyEnvelope = juce::jmax (level, keyEnvelope * keyRelease);

        if (keyEnvelope >= threshold)
        {
            holdCounter = holdSamples;
            gatePosition = juce::jmin (1.0f, gatePosition + attackStep);
        }
        else if (holdCounter > 0)
        {
            --holdCounter;
            gatePosition = juce::jmin (1.0f, gatePosition + attackStep);
        }
        else
        {
            gatePosition = juce::jmax (0.0f, gatePosition - releaseStep);
        }

        const float amount = gateAmount.getNextValue();
        const float gateGain = 1.0f + amount * (gatePosition * gatePosition - 1.0f);
        wetL *= gateGain;
        wetR *= gateGain;

        // Mezcla de potencia constante
        const float angle = mixSmooth.getNextValue() * juce::MathConstants<float>::halfPi;
        const float dryGain = std::cos (angle), wetGain = std::sin (angle);
        float outL = dryGain * dryL + wetGain * wetL;
        float outR = dryGain * dryR + wetGain * wetR;

        if (! (std::isfinite (outL) && std::isfinite (outR)))
        {
            reset();
            outL = outR = 0.0f;
        }

        left[n] = outL;
        right[n] = outR;
    }

    highPass.snapToZero();
    lowPass.snapToZero();
}
