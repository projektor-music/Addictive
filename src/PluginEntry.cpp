/*
  ==============================================================================

    PluginEntry.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"

//==============================================================================

/**
    The hook JUCE's plugin wrappers call to create the processor. One per plugin, and JUCE requires
    the exact name and calling convention.

    The caller takes ownership of the returned object, which is why it is a raw new rather than a
    smart pointer -- the wrapper's lifetime rules, not ours.

    Called once per plugin instance a host loads, on whatever thread that host uses. Nothing may
    depend on any editor or UI state existing yet: at this point none does.
*/
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AddictiveAudioProcessor();
}
