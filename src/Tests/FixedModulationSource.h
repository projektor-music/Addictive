/*
  ==============================================================================

    FixedModulationSource.h
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <array>

#include "Core/Util/Constants.h"
#include "Modulation/ModulationSource.h"

//==============================================================================
/**
    A modulation source whose output the test sets directly, for cases about everything downstream.

    Shared by every suite that needs something to assign, because the alternative is a copy per file
    and a case that fails against one copy's quirk rather than against the code under test.

    It has no behaviour at all beyond remembering what it was told. A real modulator would make each
    assertion depend on that modulator's own shape as well as on what is being tested -- an envelope
    that changed its attack curve would break a case about clamping, or about a voice's pitch.

    Test-only, and it lives under `src/Tests/` rather than beside the interface for that reason.
*/
class FixedModulationSource  : public ModulationSource
{
public:
    /** @param perVoice whether each voice reads its own value, or every voice reads one shared one. */
    explicit FixedModulationSource(const bool perVoice) : perVoice(perVoice) {}

    void prepare(double) override { ++prepareCalls; }
    void reset() override {}
    void noteOn(const int voice) override { lastNoteOn = voice; }
    void noteOnContinuing(int, int) override {}
    void noteOff(const int voice) override { lastNoteOff = voice; }

    void advance(const int samples, const ModulationContext&) override
    {
        advancedSamples += samples;
        ++advanceCalls;
    }

    [[nodiscard]] float valueFor(const int voice) const noexcept override
    {
        return perVoice ? perVoiceValues[(size_t) voice] : sharedValue;
    }

    [[nodiscard]] bool isPerVoice() const noexcept override { return perVoice; }

    /** Sets the value every voice reads. Only meaningful on a shared source. */
    void setValue(const float value) { sharedValue = value; }

    /** Sets one voice's value. Only meaningful on a per-voice source. */
    void setValueFor(const int voice, const float value) { perVoiceValues[(size_t) voice] = value; }

    int prepareCalls = 0;
    int advanceCalls = 0;
    int advancedSamples = 0;
    int lastNoteOn = -1;
    int lastNoteOff = -1;

private:
    bool perVoice;
    float sharedValue = 0.0f;
    std::array<float, Constants::maxVoices> perVoiceValues {};
};
