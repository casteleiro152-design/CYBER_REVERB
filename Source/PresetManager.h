#pragma once
#include <JuceHeader.h>

// Presets de fábrica (incrustados desde la carpeta Presets/) y presets del usuario en disco.
class PresetManager
{
public:
    explicit PresetManager (juce::AudioProcessorValueTreeState& s);

    static juce::File getUserFolder();
    static constexpr const char* extension = ".crpreset";

    int getNumFactory() const            { return factory.size(); }
    juce::StringArray getAllNames() const;
    int getCurrentIndex() const;
    juce::String getCurrentName() const;

    void loadByIndex (int index);
    void step (int delta);
    bool loadFromFile (const juce::File& file);
    bool saveToFile (const juce::File& file);

private:
    struct Factory { juce::String name, xml; };

    juce::Array<juce::File> getUserFiles() const;
    bool apply (const juce::XmlElement& xml, const juce::String& fallbackName);

    juce::AudioProcessorValueTreeState& state;
    juce::Array<Factory> factory;
};
