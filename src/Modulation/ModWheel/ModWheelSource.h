/*
  ==============================================================================

    ModWheelSource.h
    Created: 3 Oct 2026 2:37:36pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <atomic>
#include <cstdint>

#include "Core/Curve/DrawableCurve.h"
#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/ParameterRegistry.h"
#include "Modulation/ModulationSource.h"

//==============================================================================

/**
    The mod wheel as a modulation source: the wheel's position passed through the card's remap curve.

    Shared rather than per-voice, because a wheel has one position. The curve is re-read only when its
    entry's version moves, the same way the LFO re-reads its own.

    Threading: prepare() is message thread; every other call is audio thread and allocates nothing.
*/
class ModWheelSource  : public ModulationSource
{
public:
    /** Resolves the wheel parameter and the curve entry; both registries must outlive this, and `instance` picks which card's curve the one wheel passes through. */
    ModWheelSource(ParameterRegistry& registry, DomainStateRegistry& domainState, int instance);

    /** Sets the value to the curve at the current wheel position. */
    void prepare(double sampleRate) override;

    /** Sets the value to the curve at the current wheel position. */
    void reset() override;

    /** Does nothing: a wheel has no notes. */
    void noteOn(int voice) override;

    /** Does nothing: a wheel has no notes. */
    void noteOnContinuing(int voice, int fromVoice) override;

    /** Does nothing: a wheel has no notes. */
    void noteOff(int voice) override;

    /** Re-reads the curve if it changed, then evaluates it at the wheel's current position. */
    void advance(int samples, const ModulationContext& context) override;

    /** The remapped wheel, 0..1, the same for every voice. */
    [[nodiscard]] float valueFor(int voice) const noexcept override;

    /** Always false: a wheel has one position. */
    [[nodiscard]] bool isPerVoice() const noexcept override { return false; }

private:
    /** Re-reads the curve if and only if its entry's version has moved. */
    void refreshCurveIfChanged() noexcept;

    DomainStateRegistry& domainState;
    std::atomic<float>* wheel = nullptr;
    DomainStateRegistry::Handle curveEntry;
    DrawableCurve curve;
    std::uint32_t lastCurveVersion = 0;
    bool hasLoadedCurve = false;
    float value = 0.0f;
};
