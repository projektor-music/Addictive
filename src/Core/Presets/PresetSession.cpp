/*
  ==============================================================================

    PresetSession.cpp

  ==============================================================================
*/

#include "PresetSession.h"

#include <set>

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

        std::set<juce::String> keys;

        for (const auto& [key, entry] : entries)
            keys.insert(key);

        for (const auto& [key, values] : snapshots)
            keys.insert(key);

        for (const auto& key : keys)
        {
            juce::ValueTree entryNode(entryNodeID);
            entryNode.setProperty(keyProperty, key, nullptr);

            // A key with only a snapshot writes no path or name, which readFrom() takes as "no entry".
            if (const auto entry = entries.find(key); entry != entries.end())
            {
                entryNode.setProperty(pathProperty, entry->second.relativePath, nullptr);
                entryNode.setProperty(nameProperty, entry->second.displayName, nullptr);
            }

            if (const auto snapshot = snapshots.find(key); snapshot != snapshots.end())
            {
                const auto& values = snapshot->second;
                entryNode.setProperty(snapshotProperty,
                                      juce::MemoryBlock(values.data(), values.size() * sizeof(float)).toBase64Encoding(),
                                      nullptr);
            }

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
    {
        if (! child.hasType(entryNodeID))
            continue;

        const auto key = child.getProperty(keyProperty).toString();
        const auto path = child.getProperty(pathProperty).toString();
        const auto name = child.getProperty(nameProperty).toString();

        if (path.isNotEmpty() || name.isNotEmpty())
            entries[key] = { path, name };

        if (child.hasProperty(snapshotProperty))
        {
            juce::MemoryBlock block;

            if (block.fromBase64Encoding(child.getProperty(snapshotProperty).toString()))
            {
                const auto* floats = static_cast<const float*>(block.getData());
                snapshots[key] = std::vector<float>(floats, floats + block.getSize() / sizeof(float));
            }
        }
    }
}
