#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

BriizProcessor::BriizProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "BriizState", briiz::createParameterLayout()),
      presets (state, [this] { updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); }),
      settings (state)
{
    presets.showFactory (getProgramName (0));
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
    presets.showFactory (getProgramName (index));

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
    presets.writeTo (copy);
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
            state.replaceState (tree);
            presets.readFrom (tree, getProgramName (currentProgram));
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BriizProcessor();
}
