/*
  ==============================================================================

    PresetSession.cpp

  ==============================================================================
*/

#include "PresetSession.h"

//==============================================================================

juce::String PresetSession::effectKey(const int slot)
{
    return "effect" + juce::String(slot);
}

PresetSession::Entry PresetSession::get(const juce::String& key) const
{
    const juce::ScopedLock scope(lock);

    if (const auto found = entries.find(key); found != entries.end())
        return found->second;

    return {};
}

void PresetSession::set(const juce::String& key, Entry entry)
{
    const juce::ScopedLock scope(lock);

    entries[key] = std::move(entry);
    snapshots.erase(key);
}

void PresetSession::forget(const juce::String& key)
{
    const juce::ScopedLock scope(lock);

    entries.erase(key);
    snapshots.erase(key);
}

void PresetSession::clear()
{
    const juce::ScopedLock scope(lock);

    entries.clear();
    snapshots.clear();
}

bool PresetSession::hasSnapshot(const juce::String& key) const
{
    const juce::ScopedLock scope(lock);

    return snapshots.count(key) > 0;
}

void PresetSession::setSnapshot(const juce::String& key, std::vector<float> values)
{
    const juce::ScopedLock scope(lock);

    snapshots[key] = std::move(values);
}

bool PresetSession::matchesSnapshot(const juce::String& key, const std::vector<float>& values) const
{
    const juce::ScopedLock scope(lock);

    const auto found = snapshots.find(key);
    return found != snapshots.end() && found->second == values;
}

void PresetSession::writeInto(juce::ValueTree& parentState) const
{
    if (! parentState.isValid())
        return;

    parentState.removeChild(parentState.getChildWithName(sessionNodeID), nullptr);

    juce::ValueTree node(sessionNodeID);

    {
        const juce::ScopedLock scope(lock);

        for (const auto& [key, entry] : entries)
        {
            juce::ValueTree entryNode(entryNodeID);
            entryNode.setProperty(keyProperty, key, nullptr);
            entryNode.setProperty(pathProperty, entry.relativePath, nullptr);
            entryNode.setProperty(nameProperty, entry.displayName, nullptr);
            node.appendChild(entryNode, nullptr);
        }
    }

    parentState.appendChild(node, nullptr);
}

void PresetSession::readFrom(const juce::ValueTree& parentState)
{
    const auto node = parentState.getChildWithName(sessionNodeID);

    const juce::ScopedLock scope(lock);

    entries.clear();
    snapshots.clear();

    for (const auto child : node)
        if (child.hasType(entryNodeID))
            entries[child.getProperty(keyProperty).toString()]
                = { child.getProperty(pathProperty).toString(), child.getProperty(nameProperty).toString() };
}
