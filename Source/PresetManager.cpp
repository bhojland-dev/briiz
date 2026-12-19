#include "PresetManager.h"
#include "Presets.h"
#include "UserPresets.h"

namespace briiz
{
PresetManager::PresetManager (juce::AudioProcessorValueTreeState& s, std::function<void()> notify)
    : state (s), notifyHost (std::move (notify))
{
}

void PresetManager::show (Kind newKind, const juce::String& newName)
{
    {
        const juce::ScopedLock sl (lock);
        kind = newKind;
        name = newName;
    }
    ++changes;
}

juce::String PresetManager::getName() const
{
    const juce::ScopedLock sl (lock);
    return name;
}

PresetManager::Kind PresetManager::getKind() const
{
    const juce::ScopedLock sl (lock);
    return kind;
}

void PresetManager::showFactory (const juce::String& programName)
{
    show (Kind::factory, programName);
}

juce::File PresetManager::currentFile() const
{
    const juce::ScopedLock sl (lock);
    if (kind != Kind::user || name.isEmpty())
        return {};
    return userPresets::fileFor (name);
}

bool PresetManager::load (const juce::File& file)
{
    std::vector<std::pair<juce::String, float>> values;
    if (! userPresets::read (file, values))
        return false;

    applyValues (state, values);
    show (Kind::user, file.getFileNameWithoutExtension());
    notifyHost();
    return true;
}

juce::Result PresetManager::save (const juce::String& cleanedName)
{
    // A preset with the same name in other capitals is the same file on a Mac: replace it,
    // so the new spelling is the one that shows.
    if (const auto existing = userPresets::find (cleanedName);
        existing.existsAsFile() && existing.getFileNameWithoutExtension() != cleanedName)
        existing.deleteFile();

    auto result = userPresets::save (state, userPresets::fileFor (cleanedName));
    if (result.wasOk())
    {
        show (Kind::user, cleanedName);
        notifyHost();
    }
    return result;
}

juce::Result PresetManager::rename (const juce::String& cleanedName)
{
    const auto from = currentFile();
    if (! from.existsAsFile())
        return juce::Result::fail ("The preset's file is missing.");

    if (! from.moveFileTo (userPresets::fileFor (cleanedName)))
        return juce::Result::fail ("The file could not be renamed.");

    show (Kind::user, cleanedName);
    notifyHost();
    return juce::Result::ok();
}

juce::Result PresetManager::remove()
{
    const auto file = currentFile();
    if (file.existsAsFile() && ! file.moveToTrash() && ! file.deleteFile())
        return juce::Result::fail ("The file could not be deleted.");

    // The sound stays until another preset is chosen.
    show (Kind::none, "Untitled");
    notifyHost();
    return juce::Result::ok();
}

void PresetManager::writeTo (juce::ValueTree& tree) const
{
    const juce::ScopedLock sl (lock);
    tree.setProperty ("presetName", name, nullptr);
    tree.setProperty ("presetKind", kind == Kind::user ? "user" : kind == Kind::none ? "none" : "factory", nullptr);
}

void PresetManager::readFrom (const juce::ValueTree& tree, const juce::String& fallbackName)
{
    // Projects saved before 0.4.0 only know the program number.
    const auto k = tree.getProperty ("presetKind", "factory").toString();
    show (k == "user" ? Kind::user : k == "none" ? Kind::none : Kind::factory,
          tree.getProperty ("presetName", fallbackName).toString());
}
}
