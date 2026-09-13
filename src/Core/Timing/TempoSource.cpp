/*
  ==============================================================================

    TempoSource.cpp
    Created: 24 Aug 2026 9:18:40pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "TempoSource.h"

//==============================================================================

void TempoSource::setFromPlayHead(juce::AudioPlayHead* playHead) noexcept
{
    // Checked first, and before the null test, so a harness's transport is safe even from a host that
    // does report one.
    if (transportIsFixed.load(std::memory_order_relaxed))
        return;

    if (playHead == nullptr)
        return;

    // Two separate optionals, and both have to be engaged: getPosition() returning a value only
    // means the host had *some* timing information, not that tempo was part of it.
    const auto position = playHead->getPosition();

    if (! position.hasValue())
        return;

    const auto hostBpm = position->getBpm();

    // A non-positive tempo would make getBpmOrFallback()'s "safe to divide by" contract a lie,
    // so it is rejected here rather than filtered on the way out.
    if (hostBpm.hasValue() && *hostBpm > 0.0)
        bpm.store(*hostBpm, std::memory_order_relaxed);

    // Untouched when the host reports no position, the same rule the tempo follows: a host that stops
    // reporting mid-session should not drop a synced modulator back to the timeline's origin.
    const auto hostPpq = position->getPpqPosition();

    if (hostPpq.hasValue())
        ppqPosition.store(*hostPpq, std::memory_order_relaxed);

    // Stored unconditionally, unlike the other two: JUCE reports this as a plain bool rather than an
    // optional, so "the host did not say" is not a state that reaches here.
    playing.store(position->getIsPlaying(), std::memory_order_relaxed);
}

void TempoSource::setFixedTransport(const double fixedBpm, const double fixedPpqPosition,
                                    const bool isPlaying) noexcept
{
    if (fixedBpm > 0.0)
        bpm.store(fixedBpm, std::memory_order_relaxed);

    ppqPosition.store(fixedPpqPosition, std::memory_order_relaxed);
    playing.store(isPlaying, std::memory_order_relaxed);

    // Last, so a playhead call racing this one cannot land between the three stores and leave a
    // half-applied transport behind.
    transportIsFixed.store(true, std::memory_order_relaxed);
}

double TempoSource::getBpmOrFallback() const noexcept
{
    const double cached = bpm.load(std::memory_order_relaxed);

    return cached > 0.0 ? cached : fallbackBpm;
}

double TempoSource::getPpqPosition() const noexcept
{
    return ppqPosition.load(std::memory_order_relaxed);
}

bool TempoSource::isTransportPlaying() const noexcept
{
    return playing.load(std::memory_order_relaxed);
}
