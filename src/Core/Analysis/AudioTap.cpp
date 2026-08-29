/*
  ==============================================================================

    AudioTap.cpp
    Created: 29 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#include "AudioTap.h"

#include <JuceHeader.h>

#include <algorithm>
#include <cstring>

//==============================================================================

void AudioTap::prepare(const int numChannels, const int capacityPerChannel, const double newSampleRate)
{
    // Republished on every call, including the ones that do not allocate -- it is the only thing a
    // later prepare() is allowed to change.
    sampleRate.store(newSampleRate, std::memory_order_release);

    if (capacity.load(std::memory_order_acquire) != 0)
    {
        // Second and later calls do not resize, and that is the whole reason a reader is safe here:
        // the host can call prepareToPlay off the message thread while a view's timer is already
        // inside readLatestMono(), and a reallocation would free the memory it is reading.
        jassert(numChannels == channels);
        jassert(capacityPerChannel == capacity.load(std::memory_order_acquire));
        return;
    }

    jassert(numChannels >= 1 && capacityPerChannel >= 1);

    if (numChannels < 1 || capacityPerChannel < 1)
        return;

    channels = numChannels;

    // Zero-filled rather than merely sized, so a read that lands before the first push() returns
    // silence instead of whatever the allocator handed back.
    ring.assign((size_t) numChannels * (size_t) capacityPerChannel, 0.0f);

    // Released LAST, after the allocation and the channel count, because it is what a reader tests
    // before touching either. Publishing it first would let a reader into a ring that is still
    // being built.
    capacity.store(capacityPerChannel, std::memory_order_release);
}

int AudioTap::getNumChannels() const noexcept
{
    // Guarded by capacity rather than read directly: `channels` is a plain int, and it is only
    // safely visible to another thread once that thread has seen capacity's release store.
    return capacity.load(std::memory_order_acquire) != 0 ? channels : 0;
}

void AudioTap::push(const float* const* channelData, const int numChannels, const int numSamples) noexcept
{
    const int ringCapacity = capacity.load(std::memory_order_acquire);

    if (ringCapacity == 0 || numChannels < 1 || numSamples < 1 || channelData == nullptr)
        return;

    jassert(numChannels == channels);

    // A block longer than the whole ring keeps only its most recent `capacity` samples: the earlier
    // ones would be overwritten within this same call anyway. The write position still advances by
    // the full length, so the sequence counter stays honest about how much has gone past.
    const int copied = std::min(numSamples, ringCapacity);
    const int skipped = numSamples - copied;

    // Relaxed: this thread is the only writer, so it is reading back its own last store.
    const std::uint64_t position = writePosition.load(std::memory_order_relaxed);
    const std::uint64_t writeStart = position + (std::uint64_t) skipped;
    const int startIndex = (int) (writeStart % (std::uint64_t) ringCapacity);

    // Split into the run before the wrap and the run after it, so each channel is two memcpys
    // rather than a per-sample modulo.
    const int firstRun = std::min(copied, ringCapacity - startIndex);
    const int secondRun = copied - firstRun;

    for (int channel = 0; channel < channels; ++channel)
    {
        // A producer supplying fewer channels than the tap was prepared for has its last channel
        // duplicated into the remaining rows, so the mono average stays the average of what was
        // actually supplied rather than being pulled toward whatever those rows held before.
        const float* source = channelData[std::min(channel, numChannels - 1)] + skipped;
        float* row = ring.data() + (size_t) channel * (size_t) ringCapacity;

        std::memcpy(row + startIndex, source, (size_t) firstRun * sizeof(float));

        if (secondRun > 0)
            std::memcpy(row, source + firstRun, (size_t) secondRun * sizeof(float));
    }

    // Released AFTER the samples, which is the whole write half of the read protocol: a reader that
    // observes this position has necessarily observed the samples written before it.
    writePosition.store(position + (std::uint64_t) numSamples, std::memory_order_release);
}

bool AudioTap::readLatestMono(float* destination, const int numSamples) const noexcept
{
    const int ringCapacity = capacity.load(std::memory_order_acquire);

    // Loaded first and tested before anything touches `ring`, because a zero capacity means the
    // first prepare() has not finished and the vector must not be looked at yet.
    if (ringCapacity == 0 || destination == nullptr || numSamples < 1 || numSamples > ringCapacity)
        return false;

    const std::uint64_t before = writePosition.load(std::memory_order_acquire);

    // Samples that have not been written yet come back as silence at the START of the destination,
    // since the requested window's oldest end is what is missing. Handled explicitly rather than by
    // letting the counter underflow, which would land on ring slots that hold unrelated samples.
    const int available = (int) std::min(before, (std::uint64_t) ringCapacity);
    const int missing = std::max(0, numSamples - available);
    const int usable = numSamples - missing;

    if (missing > 0)
        std::fill(destination, destination + missing, 0.0f);

    // Counted back from `usable`, not from `available`: the window ends at `before` and is
    // `numSamples` long, so a ring holding far more than was asked for must still start at
    // before - numSamples rather than at its own oldest sample.
    const std::uint64_t readStart = before - (std::uint64_t) usable;
    const float inverseChannels = 1.0f / (float) channels;

    for (int sample = missing; sample < numSamples; ++sample)
    {
        const size_t index = (size_t) ((readStart + (std::uint64_t) (sample - missing))
                                       % (std::uint64_t) ringCapacity);

        float sum = 0.0f;

        for (int channel = 0; channel < channels; ++channel)
            sum += ring[(size_t) channel * (size_t) ringCapacity + index];

        // An average, not a sum, so the level does not jump the day the producer becomes stereo.
        destination[sample] = sum * inverseChannels;
    }

    const std::uint64_t after = writePosition.load(std::memory_order_acquire);

    // The writer may advance during the copy without invalidating it -- only far enough to have
    // reached back into what was taken does. That is exactly `capacity - numSamples` samples of
    // slack, which is zero when the whole ring was requested: then any write at all tears it.
    return (after - before) <= (std::uint64_t) (ringCapacity - numSamples);
}
