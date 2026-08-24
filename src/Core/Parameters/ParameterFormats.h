/*
  ==============================================================================

    ParameterFormats.h
    Created: 24 Aug 2026 10:04:11pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <atomic>
#include <memory>

//==============================================================================
/**
    How a parameter turns into text and back, grouped by the kind of quantity it measures.

    The plugin's rule is that a parameter owns its own presentation -- its unit, how it prints and
    how it parses -- so the popup, the draggable label, the host's parameter list and the
    automation lane all read one source rather than four. This namespace is that source; the
    registry attaches what it vends to every parameter at construction.

    Header-only and stateless: no owner, no initialization order to reason about. What state a
    parser needs is passed in, not reached for.

    Threading: everything here is called on the message thread, either by the host's typed-entry
    box or by the plugin's own UI.
*/
namespace ParameterFormats
{
    /**
        A cell holding a parameter's own address, published once the parameter is constructed.

        Exists so a parser can fall back to "leave the value alone". juce::AudioParameterFloat's
        valueFromString is a std::function<float(const String&)> with no failure channel -- it must
        return a number for any input, garbage included -- and the only harmless number to return
        is the value the parameter already holds. Reading that needs the parameter, which does not
        exist yet when its own attributes are being built, and JUCE's attributes are
        constructor-only so it cannot be assigned in afterwards. One word of indirection is what
        breaks the cycle: the attribute factory captures this cell, and the registry fills it in
        immediately after construction.

        Two alternatives were rejected. Snapping to the parameter's **default** is predictable, but
        a typo then silently discards the value that was being edited. Snapping to the range
        **minimum** answers a typo on sustain with -60 dB, which is silence.

        Shared rather than owned because the lambda holding it outlives the factory call that made
        it, and atomic because it is written during construction and read afterwards from the
        message thread.
    */
    using SelfRef = std::shared_ptr<std::atomic<juce::RangedAudioParameter*>>;

    /** A fresh, empty cell. One per parameter -- a parser needs *its own* parameter's value, not a neighbour's. */
    [[nodiscard]] inline SelfRef makeSelfRef()
    {
        return std::make_shared<std::atomic<juce::RangedAudioParameter*>>(nullptr);
    }
}
