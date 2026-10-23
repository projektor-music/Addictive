/*
  ==============================================================================

    PresetFormat.cpp

  ==============================================================================
*/

#include "PresetFormat.h"

//==============================================================================

void PresetFormat::stamp(juce::ValueTree& root, const juce::String& componentId)
{
    root.setProperty(formatProperty, currentFormat, nullptr);
    root.setProperty(pluginVersionProperty, juce::String(JucePlugin_VersionString), nullptr);
    root.setProperty(pluginVersionCodeProperty, currentPluginVersionCode(), nullptr);
    root.setProperty(kindProperty, componentId == globalComponentId ? "global" : "component", nullptr);
    root.setProperty(componentProperty, componentId, nullptr);
}

PresetFormat::Verdict PresetFormat::check(const juce::ValueTree& root, const juce::String& expectedComponentId)
{
    if (! root.isValid())
        return Verdict::Unreadable;

    // A missing property reads as 0, so an unstamped tree is never "newer".
    if ((int) root.getProperty(formatProperty, 0) > currentFormat
        || (int) root.getProperty(pluginVersionCodeProperty, 0) > currentPluginVersionCode())
        return Verdict::NewerVersion;

    const auto component = root.getProperty(componentProperty, globalComponentId).toString();

    return component == expectedComponentId ? Verdict::Loadable : Verdict::WrongComponent;
}

int PresetFormat::currentPluginVersionCode()
{
    return JucePlugin_VersionCode;
}

juce::String PresetFormat::describe(const Verdict verdict)
{
    switch (verdict)
    {
        case Verdict::Unreadable:     return "Preset could not be read";
        case Verdict::NewerVersion:   return "Preset was saved by a newer version of Addictive and was not loaded";
        case Verdict::WrongComponent: return "Preset belongs to a different component and was not loaded";
        case Verdict::Loadable:       break;
    }

    return {};
}
