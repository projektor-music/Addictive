/*
  ==============================================================================

    RenderFixture.cpp
    Created: 6 Oct 2026 8:39:22pm
    Author:  Projektor

  ==============================================================================
*/

#include "RenderFixture.h"

#include "PluginProcessor.h"
#include "Core/Serialization/PresetSerializer.h"
#include "Core/Managers/UserSettingsManager.h"

//==============================================================================

void RenderFixture::prepare(AddictiveAudioProcessor& processor,
                            const juce::File& preset,
                            const juce::File& settings,
                            const double bpm,
                            const double ppqPosition,
                            const bool playing,
                            const double sampleRate,
                            const int blockSize)
{
    auto& apvts = processor.getParameterRegistry().getAudioProcessorValueTreeState();

    // Both halves of the preset, not just the parameters. loadXmlFile() applies only the APVTS
    // state, which silently discarded whatever a fixture said about domain state -- so a fixture
    // could set a scale, a harmonic array or the output mute and be rendered as though it had not.
    // Domain state first and parameters second, mirroring the processor's own load order:
    // replaceState() sends the parameter changes onward immediately, so anything listening would
    // otherwise see the new parameters against the old domain state for the length of that call.
    //
    // A preset with no domain-state node resets every entry to its default, which is exactly what
    // the fixtures written before this carried implicitly.
    const auto state = PresetSerializer::parseXmlFile(preset);

    if (state.isValid())
    {
        processor.getDomainStateRegistry().readFrom(state);
        apvts.replaceState(state);
    }

    UserSettingsManager::getInstance().load(settings);

    processor.getTempoSource().setFixedTransport(bpm, ppqPosition, playing);

    processor.prepareToPlay(sampleRate, blockSize);
}
