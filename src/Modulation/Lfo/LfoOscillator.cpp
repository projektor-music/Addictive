/*
  ==============================================================================

    LfoOscillator.cpp
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "LfoOscillator.h"

#include <cmath>

#include "Core/Parameters/DomainStateConfigs.h"

//==============================================================================

namespace
{
    /**
        `phase` brought back into 0..1, whatever it came in as.

        std::fmod rather than a subtract-while loop, because a very high rate against a long chunk
        can put the raw phase hundreds of cycles past the end and a loop would then spin. The
        negative branch is for the transport path only, where a bar position before the timeline's
        origin is a real position.
    */
    float wrapPhase(const float phase) noexcept
    {
        const auto wrapped = std::fmod(phase, 1.0f);

        return wrapped < 0.0f ? wrapped + 1.0f : wrapped;
    }
}

//==============================================================================

LfoOscillator::LfoOscillator(ModulationRouter& router, DomainStateRegistry& domainStateReference, const int instance)
    : domainState(domainStateReference)
{
    rateRead = router.readFor(ModulationTargets::lfoTarget(instance, ModulationTargets::lfoRateOffset));
    timebaseRead = router.readFor(ModulationTargets::lfoTarget(instance, ModulationTargets::lfoTimebaseOffset));

    curveEntry    = domainState.resolve(DomainStateConfigs::lfoCurveID(instance));
    triggerEntry  = domainState.resolve(DomainStateConfigs::lfoTriggerID(instance));
    divisionEntry = domainState.resolve(DomainStateConfigs::lfoDivisionID(instance));

    // Loaded here as well as on every version change, so a source asked for a value before its first
    // advance() answers the drawn curve rather than DrawableCurve's own flat default.
    refreshCurveIfChanged();
}

//==============================================================================

void LfoOscillator::prepare(const double newSampleRate)
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;

    reset();
}

void LfoOscillator::reset()
{
    for (auto& phase : voicePhases)
        phase.store(0.0f, std::memory_order_relaxed);

    sharedPhase.store(0.0f, std::memory_order_relaxed);
    newestVoice.store(-1, std::memory_order_relaxed);
    newestHeld.store(false, std::memory_order_relaxed);
}

void LfoOscillator::noteOn(const int voice)
{
    if (juce::isPositiveAndBelow(voice, Constants::maxVoices))
    {
        voicePhases[(size_t) voice].store(0.0f, std::memory_order_relaxed);
        newestVoice.store(voice, std::memory_order_relaxed);
        newestHeld.store(true, std::memory_order_relaxed);
    }
}

void LfoOscillator::noteOnContinuing(const int voice, const int fromVoice)
{
    if (juce::isPositiveAndBelow(voice, Constants::maxVoices) && juce::isPositiveAndBelow(fromVoice, Constants::maxVoices))
    {
        voicePhases[(size_t) voice].store(voicePhases[(size_t) fromVoice].load(std::memory_order_relaxed),
                                          std::memory_order_relaxed);
        newestVoice.store(voice, std::memory_order_relaxed);
        newestHeld.store(true, std::memory_order_relaxed);
    }
}

void LfoOscillator::noteOff(const int voice)
{
    // The phase is left where it is, since a cycle has no release; only the playhead stops following.
    if (voice == newestVoice.load(std::memory_order_relaxed))
        newestHeld.store(false, std::memory_order_relaxed);
}

//==============================================================================

void LfoOscillator::refreshCurveIfChanged() noexcept
{
    if (! curveEntry.isValid())
        return;

    const auto version = domainState.getVersion(curveEntry);

    // Compared for inequality only, the same way the router compares the assignment entry's: the
    // counter wraps, and a wrap is indistinguishable from any other change.
    if (hasLoadedCurve && version == lastCurveVersion)
        return;

    lastCurveVersion = version;
    hasLoadedCurve = true;

    curve.readFrom(domainState, curveEntry);
}

LfoTrigger LfoOscillator::currentTrigger() const noexcept
{
    const auto stored = (int) std::lround(domainState.get(triggerEntry, 0));

    return (LfoTrigger) juce::jlimit(0, LfoTiming::triggerMax, stored);
}

void LfoOscillator::advance(const int samples, const ModulationContext& context)
{
    refreshCurveIfChanged();

    // Both through the router, so either can itself be modulated. Voiceless, because an LFO is one
    // oscillator whatever is playing -- a per-voice rate would need a phase set per voice per read,
    // which is the thing the trigger mode already decides.
    const auto timebase = (LfoTimebase) juce::jlimit(0, LfoTiming::timebaseMax,
                                                     (int) std::lround(timebaseRead.valueFor(ModulationRouter::voicelessIndex)));
    const auto division = (int) std::lround(domainState.get(divisionEntry, 0));
    const auto rateHz = rateRead.valueFor(ModulationRouter::voicelessIndex);

    const auto cycles = LfoTiming::cyclesPerSecond(timebase, rateHz, division, context.bpm);
    const auto increment = (float) ((double) cycles * (double) samples / sampleRate);

    // Transport is the one mode whose shared phase is SET rather than advanced, and it can only be
    // set from a bar position when there is a bar length to divide by -- which Hertz has none of,
    // and a stopped transport gives no moving position for. Both fall through to the accumulator, so
    // a stopped host keeps the LFO moving instead of freezing it on the last reported beat.
    const auto quarters = LfoTiming::cycleQuarters(timebase, division);
    const bool locksToTimeline = currentTrigger() == LfoTrigger::Transport && context.isPlaying
                                 && quarters > 0.0f;

    if (locksToTimeline)
        sharedPhase.store(wrapPhase((float) (context.ppqPosition / (double) quarters)),
                          std::memory_order_relaxed);
    else
        sharedPhase.store(wrapPhase(sharedPhase.load(std::memory_order_relaxed) + increment),
                          std::memory_order_relaxed);

    // Every voice advances whether or not the current mode reads it, which is what makes a mode
    // switch mid-note free: there is never a phase to reconstruct, only a different one to read.
    // Envelope holds each voice at the curve's end instead of starting another cycle.
    const bool oneShot = currentTrigger() == LfoTrigger::Envelope;

    for (auto& phase : voicePhases)
    {
        const auto advanced = phase.load(std::memory_order_relaxed) + increment;
        phase.store(oneShot ? juce::jmin(1.0f, advanced) : wrapPhase(advanced), std::memory_order_relaxed);
    }
}

//==============================================================================

float LfoOscillator::getPhase(const int voice) const noexcept
{
    if (! isPerVoice())
        return sharedPhase.load(std::memory_order_relaxed);

    if (! juce::isPositiveAndBelow(voice, Constants::maxVoices))
        return sharedPhase.load(std::memory_order_relaxed);

    return voicePhases[(size_t) voice].load(std::memory_order_relaxed);
}

float LfoOscillator::getPlayheadPosition() const noexcept
{
    if (! newestHeld.load(std::memory_order_relaxed))
        return -1.0f;

    return getPhase(newestVoice.load(std::memory_order_relaxed));
}

float LfoOscillator::valueFor(const int voice) const noexcept
{
    return curve.valueAt(getPhase(voice));
}

bool LfoOscillator::isPerVoice() const noexcept
{
    const auto trigger = currentTrigger();
    return trigger == LfoTrigger::Note || trigger == LfoTrigger::Envelope;
}
