/*
  ==============================================================================

    PresetFormat.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/** The stamp every preset root carries, and the check a load runs before applying anything. */
class PresetFormat
{
public:
    PresetFormat() = delete;

    /** Bumped when the tree shape changes in a way a reader must know about. */
    static constexpr int currentFormat = 2;

    static inline const juce::Identifier formatProperty            { "presetFormat" };
    static inline const juce::Identifier pluginVersionProperty     { "pluginVersion" };
    static inline const juce::Identifier pluginVersionCodeProperty { "pluginVersionCode" };
    static inline const juce::Identifier kindProperty              { "presetKind" };
    static inline const juce::Identifier componentProperty         { "presetComponent" };

    /** The component id of a whole-plugin preset and of a host session. */
    static inline const juce::String globalComponentId { "global" };

    enum class Verdict { Loadable, Unreadable, NewerVersion, WrongComponent };

    /** Writes all five properties onto `root`; kind is "global" for globalComponentId, else "component". */
    static void stamp(juce::ValueTree& root, const juce::String& componentId);

    /**
        Whether `root` may be applied by a loader expecting `expectedComponentId`.

        An invalid tree is Unreadable; a format or version code above this build's is NewerVersion; a
        tree with no component property counts as global, so an unstamped host session still loads.
    */
    [[nodiscard]] static Verdict check(const juce::ValueTree& root, const juce::String& expectedComponentId);

    /** This build's JucePlugin_VersionCode, behind a function so the macro stays in one .cpp. */
    [[nodiscard]] static int currentPluginVersionCode();

    /** One log line naming why a load was refused; empty for Loadable. */
    [[nodiscard]] static juce::String describe(Verdict verdict);
};
