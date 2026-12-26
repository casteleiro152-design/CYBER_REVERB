#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    using FloatRange = juce::NormalisableRange<float>;

    FloatRange skewed (float lo, float hi, float step, float centre)
    {
        FloatRange r (lo, hi, step);
        r.setSkewForCentre (centre);
        return r;
    }

    std::unique_ptr<juce::AudioParameterFloat> floatParam (const char* id, const char* name, FloatRange range, float def,
                                                           std::function<juce::String (float)> toText,
                                                           std::function<float (const juce::String&)> fromText = nullptr)
    {
        if (fromText == nullptr)
            fromText = [] (const juce::String& t) { return t.getFloatValue(); };

        return std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name, range, def,
            juce::AudioParameterFloatAttributes()
                .withStringFromValueFunction ([toText] (float v, int) { return toText (v); })
                .withValueFromStringFunction (fromText));
    }

    juce::String hertz (float v)
    {
        return v < 1000.0f ? juce::String (juce::roundToInt (v)) + " Hz" : juce::String (v / 1000.0f, 1) + " kHz";
    }

    float parseHertz (const juce::String& t)
    {
        return t.getFloatValue() * (t.containsIgnoreCase ("k") ? 1000.0f : 1.0f);
    }

    juce::String millis (float v)   { return juce::String (juce::roundToInt (v)) + " ms"; }
    juce::String percent (float v)  { return juce::String (juce::roundToInt (v)) + " %"; }
}

juce::AudioProcessorValueTreeState::ParameterLayout CyberReverbProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (floatParam (ParamID::highPass, "High Pass", FloatRange (20.0f, 1000.0f, 1.0f), 120.0f, hertz, parseHertz));
    layout.add (floatParam (ParamID::lowPass, "Low Pass", skewed (1000.0f, 20000.0f, 1.0f, 6000.0f), 12000.0f, hertz, parseHertz));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { ParamID::gate, 1 }, "Gate Reverb", true));
    layout.add (floatParam (ParamID::threshold, "Gate Threshold", skewed (-60.0f, 0.0f, 0.1f, -24.0f), -24.0f,
                            [] (float v) { return juce::String (juce::roundToInt (v)) + " dB"; }));
    layout.add (floatParam (ParamID::hold, "Gate Hold", skewed (10.0f, 1000.0f, 1.0f, 250.0f), 250.0f, millis));
    layout.add (floatParam (ParamID::release, "Gate Release", skewed (5.0f, 2000.0f, 1.0f, 600.0f), 600.0f, millis));
    layout.add (floatParam (ParamID::preDelay, "Pre-Delay", skewed (0.0f, 200.0f, 0.1f, 20.0f), 20.0f, millis));
    layout.add (floatParam (ParamID::size, "Size", FloatRange (0.0f, 100.0f, 0.1f), 75.0f, percent));
    layout.add (floatParam (ParamID::decay, "Decay", skewed (0.2f, 10.0f, 0.01f, 2.0f), 2.8f,
                            [] (float v) { return juce::String (v, 1) + " s"; }));
    layout.add (floatParam (ParamID::damp, "Damp", FloatRange (0.0f, 100.0f, 0.1f), 50.0f, percent));
    layout.add (floatParam (ParamID::mix, "Mix", FloatRange (0.0f, 100.0f, 0.1f), 35.0f, percent));

    return layout;
}

CyberReverbProcessor::CyberReverbProcessor()
    : juce::AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                             .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "CyberReverbState", createLayout()),
      presets (parameters)
{
    for (size_t i = 0; i < raw.size(); ++i)
        raw[i] = parameters.getRawParameterValue (ParamID::all[i]);
}

ReverbEngine::Parameters CyberReverbProcessor::readParameters() const
{
    // El orden coincide con ParamID::all
    ReverbEngine::Parameters p;
    p.highPassHz   = raw[0]->load();
    p.lowPassHz    = raw[1]->load();
    p.gateOn       = raw[2]->load() > 0.5f;
    p.thresholdDb  = raw[3]->load();
    p.holdMs       = raw[4]->load();
    p.releaseMs    = raw[5]->load();
    p.preDelayMs   = raw[6]->load();
    p.size         = raw[7]->load() * 0.01f;
    p.decaySeconds = raw[8]->load();
    p.damping      = raw[9]->load() * 0.01f;
    p.mix          = raw[10]->load() * 0.01f;
    return p;
}

void CyberReverbProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.setParameters (readParameters());
    engine.prepare (sampleRate, samplesPerBlock);
    engine.setParameters (readParameters());   // límites según la frecuencia de muestreo real
    engine.reset();
    monoScratch.setSize (1, juce::jmax (1, samplesPerBlock));
}

bool CyberReverbProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && (in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono());
}

void CyberReverbProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();

    if (numSamples == 0 || buffer.getNumChannels() < 2)
        return;

    if (getTotalNumInputChannels() == 1)
        buffer.copyFrom (1, 0, buffer, 0, 0, numSamples);

    const auto updatePeak = [] (std::atomic<float>& peak, float value)
    {
        auto previous = peak.load();
        while (value > previous && ! peak.compare_exchange_weak (previous, value)) {}
    };

    for (int ch = 0; ch < 2; ++ch)
        updatePeak (inputPeak[(size_t) ch], buffer.getMagnitude (ch, 0, numSamples));

    engine.setParameters (readParameters());
    engine.process (buffer.getWritePointer (0), buffer.getWritePointer (1), numSamples);

    for (int ch = 0; ch < 2; ++ch)
        updatePeak (outputPeak[(size_t) ch], buffer.getMagnitude (ch, 0, numSamples));
}

void CyberReverbProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    if (getTotalNumInputChannels() == 1 && buffer.getNumChannels() > 1)
        buffer.copyFrom (1, 0, buffer, 0, 0, buffer.getNumSamples());
}

double CyberReverbProcessor::getTailLengthSeconds() const
{
    return (double) raw[8]->load() + (double) raw[6]->load() * 0.001;
}

void CyberReverbProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = parameters.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void CyberReverbProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (parameters.state.getType()))
            parameters.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* CyberReverbProcessor::createEditor()
{
    return new CyberReverbEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CyberReverbProcessor();
}
