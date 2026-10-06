/*
  ==============================================================================

    RenderFixture.h
    Created: 6 Oct 2026 8:39:22pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

class AddictiveAudioProcessor;

//==============================================================================

namespace RenderFixture
{
    /**
        Loads a fixture into a freshly constructed processor and prepares it to render.

        Domain state is applied before parameters, mirroring the processor's own load order; a preset
        that fails to parse leaves every value at its default. Loads `settings` through the global
        UserSettingsManager, so it mutates process-wide state. The transport is latched before
        prepareToPlay(), because that call resets what a free-running phase is measured from.
    */
    void prepare(AddictiveAudioProcessor& processor,
                 const juce::File& preset,
                 const juce::File& settings,
                 double bpm,
                 double ppqPosition,
                 bool playing,
                 double sampleRate,
                 int blockSize);
}
