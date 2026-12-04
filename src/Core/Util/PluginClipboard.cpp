/*
  ==============================================================================

    PluginClipboard.cpp
    Created: 4 Dec 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "PluginClipboard.h"

//==============================================================================
PluginClipboard& PluginClipboard::getInstance()
{
    static PluginClipboard instance;
    return instance;
}

void PluginClipboard::set(const juce::ValueTree& content)
{
    kindName = content.getType().toString();
    xml = content.toXmlString();
}

juce::ValueTree PluginClipboard::get(const juce::Identifier& kind) const
{
    return holds(kind) ? juce::ValueTree::fromXml(xml) : juce::ValueTree();
}

bool PluginClipboard::holds(const juce::Identifier& kind) const
{
    return xml.isNotEmpty() && kindName == kind.toString();
}
