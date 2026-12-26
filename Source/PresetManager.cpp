#include "PresetManager.h"
#include "Parameters.h"

PresetManager::PresetManager (juce::AudioProcessorValueTreeState& s) : state (s)
{
    juce::StringArray resources;

    for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
        if (juce::String (BinaryData::originalFilenames[i]).endsWith (extension))
            resources.add (juce::String (BinaryData::originalFilenames[i]) + "|" + BinaryData::namedResourceList[i]);

    resources.sort (false);   // el prefijo 01_, 02_... fija el orden

    for (const auto& entry : resources)
    {
        int size = 0;
        const auto* data = BinaryData::getNamedResource (entry.fromFirstOccurrenceOf ("|", false, false).toRawUTF8(), size);
        const auto text = juce::String::fromUTF8 (data, size);

        if (auto xml = juce::parseXML (text))
            factory.add ({ xml->getStringAttribute ("name"), text });
    }
}

juce::File PresetManager::getUserFolder()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
        .getChildFile ("CYBER REVERB").getChildFile ("Presets");
}

juce::Array<juce::File> PresetManager::getUserFiles() const
{
    auto files = getUserFolder().findChildFiles (juce::File::findFiles, false, juce::String ("*") + extension);
    files.sort();
    return files;
}

juce::StringArray PresetManager::getAllNames() const
{
    juce::StringArray names;
    for (const auto& f : factory)         names.add (f.name);
    for (const auto& f : getUserFiles())  names.add (f.getFileNameWithoutExtension());
    return names;
}

juce::String PresetManager::getCurrentName() const
{
    return state.state.getProperty ("presetName", factory.isEmpty() ? juce::String() : factory.getReference (0).name);
}

int PresetManager::getCurrentIndex() const
{
    const auto name = getCurrentName();

    if ((bool) state.state.getProperty ("presetIsUser", false))
    {
        const auto files = getUserFiles();
        for (int i = 0; i < files.size(); ++i)
            if (files[i].getFileNameWithoutExtension() == name)
                return factory.size() + i;
        return -1;
    }

    for (int i = 0; i < factory.size(); ++i)
        if (factory.getReference (i).name == name)
            return i;

    return -1;
}

void PresetManager::loadByIndex (int index)
{
    if (juce::isPositiveAndBelow (index, factory.size()))
    {
        if (auto xml = juce::parseXML (factory.getReference (index).xml))
            if (apply (*xml, factory.getReference (index).name))
                state.state.setProperty ("presetIsUser", false, nullptr);
        return;
    }

    const auto files = getUserFiles();
    if (juce::isPositiveAndBelow (index - factory.size(), files.size()))
        loadFromFile (files[index - factory.size()]);
}

void PresetManager::step (int delta)
{
    const int total = getAllNames().size();
    if (total == 0)
        return;

    int index = getCurrentIndex();
    if (index < 0)
        index = delta > 0 ? -1 : 0;

    loadByIndex (((index + delta) % total + total) % total);
}

bool PresetManager::apply (const juce::XmlElement& xml, const juce::String& fallbackName)
{
    if (! xml.hasTagName ("CyberReverbPreset") || xml.getChildByName ("PARAM") == nullptr)
        return false;

    for (auto* element : xml.getChildWithTagNameIterator ("PARAM"))
    {
        auto* parameter = state.getParameter (element->getStringAttribute ("id"));
        const auto value = (float) element->getDoubleAttribute ("value");

        if (parameter != nullptr && element->hasAttribute ("value") && std::isfinite (value))
        {
            parameter->beginChangeGesture();
            parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
            parameter->endChangeGesture();
        }
    }

    state.state.setProperty ("presetName", fallbackName, nullptr);
    return true;
}

bool PresetManager::loadFromFile (const juce::File& file)
{
    auto xml = juce::parseXML (file);

    if (xml == nullptr || ! apply (*xml, file.getFileNameWithoutExtension()))
        return false;

    state.state.setProperty ("presetIsUser", true, nullptr);
    return true;
}

bool PresetManager::saveToFile (const juce::File& file)
{
    juce::XmlElement xml ("CyberReverbPreset");
    xml.setAttribute ("name", file.getFileNameWithoutExtension());
    xml.setAttribute ("version", 1);

    for (const auto* id : ParamID::all)
    {
        auto* element = xml.createNewChildElement ("PARAM");
        element->setAttribute ("id", id);
        element->setAttribute ("value", (double) state.getRawParameterValue (id)->load());
    }

    if (! file.getParentDirectory().createDirectory() || ! xml.writeTo (file))
        return false;

    state.state.setProperty ("presetName", file.getFileNameWithoutExtension(), nullptr);
    state.state.setProperty ("presetIsUser", true, nullptr);
    return true;
}
