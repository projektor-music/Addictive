/*
  ==============================================================================

    PresetSession.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <map>
#include <vector>

//==============================================================================
/** Which preset each browser shows and the values it was clean at; thread-safe, owned by the processor. */
class PresetSession
{
public:
    /** One browser's current preset. */
    struct Entry
    {
        /** Relative to the target's library folder, '/'-separated; empty when no file backs the state. */
        juce::String relativePath;
        /** What the browser draws. */
        juce::String displayName { "Init" };
    };

    static inline const juce::String globalKey     { "global" };
    static inline const juce::String overtoneKey   { "overtone" };
    static inline const juce::String modulationKey { "modulation" };

    /** The key of generator `generator`'s browser, 0-based; generator 0 keeps overtoneKey. */
    [[nodiscard]] static juce::String generatorKey(const int generator)
    {
        return generator == 0 ? overtoneKey : overtoneKey + juce::String(generator + 1);
    }

    /** "effect" followed by the slot number. */
    [[nodiscard]] static juce::String effectKey(int slot);

    /** The entry under `key`, or a default Entry when none is stored. */
    [[nodiscard]] Entry get(const juce::String& key) const;

    /** Stores `entry` and drops `key`'s snapshot. */
    void set(const juce::String& key, Entry entry);

    /** Drops `key`'s entry and snapshot. */
    void forget(const juce::String& key);

    /** Drops every entry and snapshot. */
    void clear();

    /** Whether `key` has a clean snapshot to compare against. */
    [[nodiscard]] bool hasSnapshot(const juce::String& key) const;

    /** Stores `values` as `key`'s clean state, replacing any earlier snapshot. */
    void setSnapshot(const juce::String& key, std::vector<float> values);

    /** False when `key` has no snapshot. */
    [[nodiscard]] bool matchesSnapshot(const juce::String& key, const std::vector<float>& values) const;

    /** Replaces any existing session child of `parentState` with one ENTRY child per key holding an entry or a snapshot. */
    void writeInto(juce::ValueTree& parentState) const;

    /** Restores every entry and snapshot from `parentState`'s session child, or clears both when it has none. */
    void readFrom(const juce::ValueTree& parentState);

private:
    static inline const juce::Identifier sessionNodeID { "PRESETSESSION" };
    // `key` rather than `id`, so AudioProcessorValueTreeState::setNewState() never mistakes an entry for a parameter.
    static inline const juce::Identifier entryNodeID   { "ENTRY" };
    static inline const juce::Identifier keyProperty   { "key" };
    static inline const juce::Identifier pathProperty  { "path" };
    static inline const juce::Identifier nameProperty  { "name" };
    // The snapshot's floats as base64, so a reopened browser still knows what it was clean at.
    static inline const juce::Identifier snapshotProperty { "snapshot" };

    juce::CriticalSection lock;
    std::map<juce::String, Entry> entries;
    std::map<juce::String, std::vector<float>> snapshots;
};
