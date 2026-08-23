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

    DO NOT move this back into PluginProcessor.cpp, which is where JUCE more commonly puts it. Doing
    so is not a style regression whose only cost is a dead symbol -- it reintroduces a link failure of
    the test binary, which is what the split was made to fix. It is a separate translation unit on
    purpose, and the mechanism is linker granularity rather than any build-system exclusion -- CMake
    globs every .cpp here wholesale and filters nothing by name. The
    test target links the plugin as a static library, and a linker pulls in only object files that
    resolve a symbol something references; nothing in the tests calls this function, so this object
    never comes along. At the bottom of PluginProcessor.cpp -- a translation unit the tests *do*
    reference -- it would.

    That is also why this file must stay one function long: its value is that nothing references it,
    and anything added here inherits that same free ride into the test binary.

    It is additionally the template for a family rather than a one-off. The planned per-section
    plugins each need their own entry point returning their own processor type, carved from this same
    shared core.
*/
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AddictiveAudioProcessor();
}
