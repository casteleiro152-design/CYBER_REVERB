#include "PluginEditor.h"

CyberReverbEditor::CyberReverbEditor (CyberReverbProcessor& p)
    : juce::AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&lookAndFeel);

    canvas.background = juce::ImageCache::getFromMemory (BinaryData::background_png, BinaryData::background_pngSize);
    canvas.setSize (designWidth, designHeight);
    addAndMakeVisible (canvas);

    const juce::Colour white (0xffe4fdff), cyan (0xff14dcff), blue (0xff3566ff),
                       pinkLight (0xffffe0ff), pink (0xffd83cff), violet (0xff8a2cff);

    //           índice  parámetro         centro      tapa   arco  grosor colores          texto
    addControl (0, ParamID::highPass,   170, 411, 42.0f, 50.0f,  9.0f, white, cyan,       516, 26.0f);
    addControl (1, ParamID::lowPass,    384, 411, 42.0f, 50.0f,  9.0f, white, cyan,       516, 26.0f);
    addControl (2, ParamID::threshold, 1220, 412, 43.0f, 50.5f,  8.0f, pinkLight, pink,   516, 26.0f);
    addControl (3, ParamID::hold,      1382, 412, 43.0f, 50.5f,  8.0f, pinkLight, pink,   516, 26.0f);
    addControl (4, ParamID::release,   1546, 412, 43.0f, 50.5f,  8.0f, pinkLight, pink,   516, 26.0f);
    addControl (5, ParamID::preDelay,   352, 716, 55.0f, 65.0f, 10.0f, white, blue,       851, 28.0f);
    addControl (6, ParamID::size,       591, 716, 55.0f, 65.0f, 11.0f, white, cyan,       851, 28.0f);
    addControl (7, ParamID::decay,      836, 716, 79.0f, 93.0f, 13.0f, pinkLight, pink,   872, 30.0f);
    addControl (8, ParamID::damp,      1089, 716, 55.0f, 65.0f, 11.0f, white, cyan,       851, 28.0f);
    addControl (9, ParamID::mix,       1326, 716, 55.0f, 65.0f, 10.0f, white, violet,     851, 28.0f);

    controls[7].knob->getProperties().set ("noPointer", true);   // el diseño no lleva aguja en DECAY

    gateSwitch.setBounds (1528, 292, 80, 32);
    canvas.addAndMakeVisible (gateSwitch);
    gateAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.parameters,
                                                                                             ParamID::gate, gateSwitch);

    presetBox.setBounds (1069, 144, 329, 64);
    previousButton.setBounds (988, 147, 58, 57);
    nextButton.setBounds (1400, 144, 45, 64);
    saveButton.setBounds (1483, 147, 63, 57);
    loadButton.setBounds (1562, 147, 63, 57);

    for (auto* c : std::initializer_list<juce::Component*> { &presetBox, &previousButton, &nextButton, &saveButton, &loadButton })
        canvas.addAndMakeVisible (c);

    presetBox.onClick      = [this] { showPresetMenu(); };
    previousButton.onClick = [this] { processor.presets.step (-1); timerCallback(); };
    nextButton.onClick     = [this] { processor.presets.step (1);  timerCallback(); };
    saveButton.onClick     = [this] { savePreset(); };
    loadButton.onClick     = [this] { loadPreset(); };

    inputMeter.setBounds (90, 613, 73, 217);
    outputMeter.setBounds (1522, 613, 65, 217);
    canvas.addAndMakeVisible (inputMeter);
    canvas.addAndMakeVisible (outputMeter);

    const int storedWidth = juce::jlimit (836, designWidth, (int) processor.parameters.state.getProperty ("uiWidth", 1100));

    setResizable (true, true);
    setResizeLimits (836, 471, designWidth, designHeight);
    getConstrainer()->setFixedAspectRatio ((double) designWidth / (double) designHeight);
    setSize (storedWidth, juce::roundToInt (storedWidth * (double) designHeight / designWidth));

    timerCallback();
    startTimerHz (30);
}

CyberReverbEditor::~CyberReverbEditor()
{
    stopTimer();
    juce::PopupMenu::dismissAllActiveMenus();
    setLookAndFeel (nullptr);
}

void CyberReverbEditor::addControl (int index, const char* id, int cx, int cy, float cap, float arc, float width,
                                    juce::Colour start, juce::Colour end, int textY, float textSize)
{
    auto& c = controls[(size_t) index];
    c.knob = std::make_unique<NeonKnob> (cap, arc, width, start, end);

    const int half = juce::roundToInt (arc + 22.0f);
    c.knob->setBounds (cx - half, cy - half, half * 2, half * 2);
    canvas.addAndMakeVisible (*c.knob);

    c.value.setBounds (cx - 70, textY - 16, 140, 32);
    c.value.setJustificationType (juce::Justification::centred);
    c.value.setFont (juce::Font (juce::FontOptions (textSize)));
    c.value.setColour (juce::Label::textColourId, juce::Colour (0xff8fb4ff));
    c.value.setInterceptsMouseClicks (false, false);
    canvas.addAndMakeVisible (c.value);

    c.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.parameters, id, *c.knob);

    auto* slider = c.knob.get();
    auto* label = &c.value;
    slider->onValueChange = [slider, label]
    {
        label->setText (slider->getTextFromValue (slider->getValue()), juce::dontSendNotification);
    };
    slider->onValueChange();
}

void CyberReverbEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black);
}

void CyberReverbEditor::resized()
{
    canvas.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) designWidth));
    processor.parameters.state.setProperty ("uiWidth", getWidth(), nullptr);
}

void CyberReverbEditor::timerCallback()
{
    const float inL = processor.takeInputPeak (0), inR = processor.takeInputPeak (1);
    const float outL = processor.takeOutputPeak (0), outR = processor.takeOutputPeak (1);
    inputMeter.push (inL, inR);
    outputMeter.push (outL, outR);

    presetBox.setPresetName (processor.presets.getCurrentName());

    // Los controles del gate se atenúan cuando está apagado
    const float alpha = gateSwitch.getToggleState() ? 1.0f : 0.45f;
    for (size_t i = 2; i <= 4; ++i)
        controls[i].knob->setAlpha (alpha);
}

void CyberReverbEditor::showPresetMenu()
{
    const auto names = processor.presets.getAllNames();
    const int current = processor.presets.getCurrentIndex();
    const int numFactory = processor.presets.getNumFactory();

    juce::PopupMenu menu;
    menu.setLookAndFeel (&lookAndFeel);
    menu.addSectionHeader ("FACTORY");

    for (int i = 0; i < names.size(); ++i)
    {
        if (i == numFactory)
        {
            menu.addSeparator();
            menu.addSectionHeader ("USER");
        }
        menu.addItem (i + 1, names[i], true, i == current);
    }

    juce::Component::SafePointer<CyberReverbEditor> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (presetBox).withParentComponent (this),
                        [safe] (int result)
                        {
                            if (safe != nullptr && result > 0)
                            {
                                safe->processor.presets.loadByIndex (result - 1);
                                safe->timerCallback();
                            }
                        });
}

void CyberReverbEditor::savePreset()
{
    const auto folder = PresetManager::getUserFolder();
    folder.createDirectory();

    chooser = std::make_unique<juce::FileChooser> ("Guardar preset", folder.getChildFile (juce::String ("Mi preset") + PresetManager::extension),
                                                   juce::String ("*") + PresetManager::extension);

    juce::Component::SafePointer<CyberReverbEditor> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                          [safe] (const juce::FileChooser& fc)
                          {
                              const auto file = fc.getResult();
                              if (safe == nullptr || file == juce::File())
                                  return;

                              if (! safe->processor.presets.saveToFile (file.withFileExtension (PresetManager::extension)))
                                  safe->showError ("No se pudo guardar el preset en esa carpeta.");

                              safe->timerCallback();
                          });
}

void CyberReverbEditor::loadPreset()
{
    const auto folder = PresetManager::getUserFolder();
    folder.createDirectory();

    chooser = std::make_unique<juce::FileChooser> ("Cargar preset", folder, juce::String ("*") + PresetManager::extension);

    juce::Component::SafePointer<CyberReverbEditor> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [safe] (const juce::FileChooser& fc)
                          {
                              const auto file = fc.getResult();
                              if (safe == nullptr || file == juce::File())
                                  return;

                              if (! safe->processor.presets.loadFromFile (file))
                                  safe->showError ("El archivo no es un preset de CYBER REVERB.");

                              safe->timerCallback();
                          });
}

void CyberReverbEditor::showError (const juce::String& message)
{
    juce::AlertWindow::showAsync (juce::MessageBoxOptions().withIconType (juce::MessageBoxIconType::WarningIcon)
                                      .withTitle ("CYBER REVERB").withMessage (message).withButton ("OK")
                                      .withAssociatedComponent (this),
                                  nullptr);
}
