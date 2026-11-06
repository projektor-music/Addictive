/*
  ==============================================================================

    DisperserInsert.h
    Created: 1 Nov 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Generate/Overtone/Inserts/HarmonicInsert.h"
#include "Generate/Overtone/Inserts/InsertLibrary.h"

//==============================================================================
/** A cascade of all-pass stages over each voice's harmonics, on phase alone. */
class DisperserInsert final : public HarmonicInsert
{
public:
    /** Generic parameter rows. */
    enum Parameter { Frequency, Pinch };

    /** All-pass stages at 100 % Amount. */
    static constexpr int stageCount = 8;

    /** Does nothing: the whole effect is per voice. */
    void apply(CookedArrays&, const InsertDepths&, const InsertParams&) const noexcept override {}

    [[nodiscard]] bool respondsPerVoice() const noexcept override { return true; }

    /**
        Delays each harmonic by the cascade's phase, as a phase or, with Phase Cycles, as an onset.

        @param input    the voice's harmonics.
        @param depths   Amount as the phase depth, and whether Phase Cycles is on.
        @param params   the two rows, each 0..1.
        @param response the arrays to fold into.
    */
    void applyToVoice(const VoiceResponseInput& input, const InsertDepths& depths, const InsertParams& params,
                      VoiceResponse& response) const noexcept override;

    /** One stage's unwrapped phase at `hz` in radians, falling from 0 through -pi at `frequencyHz` to -2 pi. */
    [[nodiscard]] static double stagePhase(double frequencyHz, double q, double sampleRate, double hz) noexcept;

    /** What the picker and the header call this effect. */
    [[nodiscard]] static juce::String displayName();

    /** The type-level facts about this effect. */
    [[nodiscard]] static InsertDescription describe();

    /** The delay in cycles across log frequency; message thread. */
    static void paintPreview(juce::Graphics& g, juce::Rectangle<int> area, const DomainStateRegistry& state,
                             const InsertParams& params, int block, int generator);
};
