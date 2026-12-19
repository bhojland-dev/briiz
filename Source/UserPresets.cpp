#include "UserPresets.h"

namespace briiz::userPresets
{
juce::File folder()
{
   #if JUCE_MAC
    return juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Library/Audio/Presets/Briiz");
   #else
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Briiz/Presets");
   #endif
}

juce::Array<juce::File> list()
{
    auto files = folder().findChildFiles (juce::File::findFiles, false, juce::String ("*") + extension);
    std::sort (files.begin(), files.end(), [] (const juce::File& a, const juce::File& b)
    {
        return a.getFileNameWithoutExtension().compareNatural (b.getFileNameWithoutExtension()) < 0;
    });
    return files;
}

juce::String cleanName (const juce::String& name)
{
    juce::String out;
    for (auto c : name)
        if (c >= 32 && c != 127 && ! juce::String ("/\\:*?\"<>|").containsChar (c))
            out << juce::String::charToString (c);

    out = out.trim();
    while (out.startsWithChar ('.'))   // a leading dot would hide the file
        out = out.substring (1).trimStart();
    return out.substring (0, 40).trimEnd();
}

juce::File fileFor (const juce::String& cleanedName)
{
    return folder().getChildFile (cleanedName + extension);
}

juce::File find (const juce::String& name)
{
    for (const auto& f : list())
        if (f.getFileNameWithoutExtension().equalsIgnoreCase (name))
            return f;
    return {};
}

juce::Result save (juce::AudioProcessorValueTreeState& state, const juce::File& file)
{
    if (auto made = file.getParentDirectory().createDirectory(); made.failed())
        return made;

    juce::XmlElement xml ("BriizPreset");
    xml.setAttribute ("version", 1);
    for (auto* p : state.processor.getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
        {
            auto* e = xml.createNewChildElement ("PARAM");
            e->setAttribute ("id", rp->getParameterID());
            e->setAttribute ("value", rp->convertFrom0to1 (rp->getValue()));
        }

    if (! xml.writeTo (file))
        return juce::Result::fail ("The file could not be written.");
    return juce::Result::ok();
}

bool read (const juce::File& file, std::vector<std::pair<juce::String, float>>& values)
{
    auto xml = juce::XmlDocument::parse (file);
    if (xml == nullptr || ! xml->hasTagName ("BriizPreset"))
        return false;

    values.clear();
    for (auto* e : xml->getChildWithTagNameIterator ("PARAM"))
        if (e->hasAttribute ("id") && e->hasAttribute ("value"))
            values.emplace_back (e->getStringAttribute ("id"), (float) e->getDoubleAttribute ("value"));
    return true;
}
}
