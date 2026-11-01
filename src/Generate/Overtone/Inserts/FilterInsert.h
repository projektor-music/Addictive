/*
  ==============================================================================

    FilterInsert.h
    Created: 1 Nov 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Generate/Overtone/Inserts/HarmonicInsert.h"
#include "Generate/Overtone/Inserts/InsertLibrary.h"

//==============================================================================
/** The effects filter as a response over each voice's harmonics, on volume and phase. */
class FilterInsert final : public HarmonicInsert
{
public:
    /** Generic parameter rows. */
    enum Parameter { Cutoff, Resonance, KeyTrack, Mix, Output };

    /** Option lanes. */
    enum Option { Type, Slope };

    /** The note cutoff is authored at, matching the effects filter's pivot. */
    static constexpr int keyTrackPivot = 60;

    /** Peak's fixed boost, since the insert has no Peak Gain control. */
    static constexpr float peakGainDb = 12.0f;

    /** Does nothing: the whole effect is per voice. */
    void apply(CookedArrays&, const InsertDepths&, const InsertParams&) const noexcept override {}

    [[nodiscard]] bool respondsPerVoice() const noexcept override { return true; }

    /**
        Folds the filter's response for one voice into `response`.

        @param input    the voice's harmonics.
        @param depths   how much reaches volume and phase, each 0..1.
        @param params   the five rows, each 0..1, and the type and slope options.
        @param response the arrays to fold into.
    */
    void applyToVoice(const VoiceResponseInput& input, const InsertDepths& depths, const InsertParams& params,
                      VoiceResponse& response) const noexcept override;

    /** Cutoff in Hz for its `normalised` value and a voice at `note`, clamped to 20 Hz .. 0.45 x the sample rate. */
    [[nodiscard]] static double cutoffHz(float normalised, float keyTrack, double note, double sampleRate) noexcept;

    /** What the picker and the header call this effect. */
    [[nodiscard]] static juce::String displayName();

    /** The type-level facts about this effect. */
    [[nodiscard]] static InsertDescription describe();

    /** The response in dB across log frequency at the pivot note; message thread. */
    static void paintPreview(juce::Graphics& g, juce::Rectangle<int> area, const DomainStateRegistry& state,
                             const InsertParams& params, int block, int generator);
};
