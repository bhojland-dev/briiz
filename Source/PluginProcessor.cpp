#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

BriizProcessor::BriizProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "BriizState", briiz::createParameterLayout()),
      settings (state)
{
    presetName = getProgramName (0);
}

bool BriizProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void BriizProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
    keyboardState.reset();
}

void BriizProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    // Merge notes from the on-screen keyboard into the host's MIDI.
    keyboardState.processNextMidiBuffer (midi, 0, buffer.getNumSamples(), true);

    engine.setUiPitchBend (uiPitchBend.load());
    engine.process (buffer, midi, settings.read());
}

juce::AudioProcessorEditor* BriizProcessor::createEditor()
{
    return new BriizEditor (*this);
}

int BriizProcessor::getNumPrograms()
{
    return (int) briiz::factoryPresets().size();
}

void BriizProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, getNumPrograms()))
        return;
    currentProgram = index;
    briiz::applyPreset (state, index);
    setPreset (PresetKind::factory, getProgramName (index));

    // Tell the host the program changed. Without this a VST3 host keeps its own "Program"
    // parameter at the old value and can switch the sound back, and an AU host keeps showing
    // (and restoring) the old preset.
    updateHostDisplay (ChangeDetails().withProgramChanged (true));
}

const juce::String BriizProcessor::getProgramName (int index)
{
    if (juce::isPositiveAndBelow (index, getNumPrograms()))
        return briiz::factoryPresets()[(size_t) index].name;
    return {};
}

void BriizProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto copy = state.copyState();
    copy.setProperty ("program", currentProgram, nullptr);
    {
        const juce::ScopedLock sl (presetLock);
        copy.setProperty ("presetName", presetName, nullptr);
        copy.setProperty ("presetKind", presetKind == PresetKind::user ? "user"
                                      : presetKind == PresetKind::none ? "none" : "factory", nullptr);
    }
    if (auto xml = copy.createXml())
        copyXmlToBinary (*xml, destData);
}

void BriizProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (state.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentProgram = juce::jlimit (0, getNumPrograms() - 1, (int) tree.getProperty ("program", 0));

            // Projects saved before 0.4.0 only know the program number.
            const auto kind = tree.getProperty ("presetKind", "factory").toString();
            const auto name = tree.getProperty ("presetName", getProgramName (currentProgram)).toString();
            state.replaceState (tree);
            setPreset (kind == "user" ? PresetKind::user : kind == "none" ? PresetKind::none : PresetKind::factory, name);
        }
}

// ---------------------------------------------------------------------------- user presets
void BriizProcessor::setPreset (PresetKind kind, const juce::String& name)
{
    {
        const juce::ScopedLock sl (presetLock);
        presetKind = kind;
        presetName = name;
    }
    ++presetChanges;
}

juce::String BriizProcessor::getPresetName() const
{
    const juce::ScopedLock sl (presetLock);
    return presetName;
}

BriizProcessor::PresetKind BriizProcessor::getPresetKind() const
{
    const juce::ScopedLock sl (presetLock);
    return presetKind;
}

juce::File BriizProcessor::currentUserPresetFile() const
{
    const juce::ScopedLock sl (presetLock);
    if (presetKind != PresetKind::user || presetName.isEmpty())
        return {};
    return briiz::userPresets::fileFor (presetName);
}

bool BriizProcessor::loadUserPreset (const juce::File& file)
{
    std::vector<std::pair<juce::String, float>> values;
    if (! briiz::userPresets::read (file, values))
        return false;

    briiz::applyValues (state, values);
    setPreset (PresetKind::user, file.getFileNameWithoutExtension());
    updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
    return true;
}

juce::Result BriizProcessor::saveUserPreset (const juce::String& cleanedName)
{
    // A preset with the same name in other capitals is the same file on a Mac: replace it,
    // so the new spelling is the one that shows.
    for (const auto& f : briiz::userPresets::list())
        if (f.getFileNameWithoutExtension().equalsIgnoreCase (cleanedName)
            && f.getFileNameWithoutExtension() != cleanedName)
            f.deleteFile();

    auto result = briiz::userPresets::save (state, briiz::userPresets::fileFor (cleanedName));
    if (result.wasOk())
    {
        setPreset (PresetKind::user, cleanedName);
        updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
    }
    return result;
}

juce::Result BriizProcessor::renameUserPreset (const juce::String& cleanedName)
{
    const auto from = currentUserPresetFile();
    if (! from.existsAsFile())
        return juce::Result::fail ("The preset's file is missing.");

    const auto to = briiz::userPresets::fileFor (cleanedName);
    if (! from.moveFileTo (to))
        return juce::Result::fail ("The file could not be renamed.");

    setPreset (PresetKind::user, cleanedName);
    updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
    return juce::Result::ok();
}

juce::Result BriizProcessor::deleteUserPreset()
{
    const auto file = currentUserPresetFile();
    if (file.existsAsFile() && ! file.moveToTrash() && ! file.deleteFile())
        return juce::Result::fail ("The file could not be deleted.");

    // The sound stays until another preset is chosen.
    setPreset (PresetKind::none, "Untitled");
    updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
    return juce::Result::ok();
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BriizProcessor();
}
