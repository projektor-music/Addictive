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
}

double TempoSource::getBpmOrFallback() const noexcept
{
    const double cached = bpm.load(std::memory_order_relaxed);

    return cached > 0.0 ? cached : fallbackBpm;
}
