/*
  ==============================================================================

    ManualAnchor.h
    Created: 4 Oct 2026 10:46:28pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================

/** How a component names its manual entry, and whether manual mode leaves it working. Message thread only. */
namespace ManualAnchor
{
    /** Gives `component` the anchor `anchor`, stored as its componentID. */
    void set(juce::Component& component, const juce::String& anchor);

    /** `component`'s componentID, else its edited value's storage ID when it is a ParameterEditable, else empty. */
    [[nodiscard]] juce::String of(juce::Component& component);

    /** Marks `component` and everything inside it as chrome, which manual mode never intercepts. */
    void markChrome(juce::Component& component);

    /** Whether `component` or any ancestor is marked chrome, or is a juce::ScrollBar. */
    [[nodiscard]] bool isWithinChrome(const juce::Component* component);
}
