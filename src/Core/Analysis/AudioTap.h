/*
  ==============================================================================

    AudioTap.h
    Created: 29 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <atomic>
#include <cstdint>
#include <vector>

//==============================================================================
/**
    A fixed point in the signal path that publishes recent audio for display: an N-channel ring of
    raw samples, written by the audio thread and readable at any time by any number of analyzers.

    **It is a history buffer, not a queue, and that is the decision everything else follows from.**
    Reading does not consume. Two analyzers -- an oscilloscope and a spectrum -- read the same tap
    independently, and neither destroys the other's data. `juce::AbstractFifo` is documented as
    single-reader/single-writer with consume semantics, so using one here would have forced a
    separate FIFO per view. Nothing here needs every sample delivered exactly once, which is the one
    property a queue exists to provide.

    **Raw samples cross the boundary; every transform happens on the reader's thread.** A tap
    carrying FFT bins would serve only consumers wanting that exact size, window and averaging, so
    the second analyzer wanting anything different turns one primitive into two. It also keeps an
    O(n log n) burst off `processBlock()`, which is already the hot loop.

    **It is general on purpose, not by speculation.** More analyzers are planned, and the spectrum's
    own justification is being comparable against a second scope later in the effects chain -- an
    argument that only pays off once a second instance exists.

    Threading:
    - `push()` is **audio thread only**, and there may be exactly **one** producer. Single-producer
      is an invariant, not a preference: there is one write position and no reservation protocol.
      A second concurrent producer corrupts the ring silently, and nothing here detects it.
    - `readLatestMono()` is safe from **any thread**, concurrently with `push()` and with any number
      of other readers.
    - `prepare()` is **message thread / prepareToPlay only**. It allocates.

    **The allocation happens once and never moves.** A later `prepare()` -- a sample-rate change,
    say -- stores the new rate and nothing else; it does not resize, reallocate or clear the ring.
    That is what makes a reader safe against a `prepare()` it cannot be stopped from overlapping:
    the host may call `prepareToPlay` off the message thread while a view's timer is already inside
    a read, and a resized `std::vector` would pull the memory out from under it. The cost is that
    the first window after a rate change still holds samples captured at the old rate; it is
    overwritten within one window's worth of audio, and it is a picture rather than a measurement.

    **Reading is validity-checked rather than locked.** The write position doubles as a sequence
    counter: a reader notes it, copies backwards from it, re-reads it, and reports failure if the
    writer advanced far enough to have overwritten part of what was copied. **A false return is
    normal, not an error** -- it means "try again next tick", and a caller should keep the frame it
    already had rather than draw a torn one.

    **Channels are stored, not interpreted.** The ring holds every channel it was prepared for, and
    `readLatestMono()` averages them. An average rather than a sum, so the level does not jump with
    channel count. **A mono average cancels out-of-phase stereo content**, so a future stereo
    producer can show a null here that is not audible as one -- worth stating, because a silent
    trace over audible sound reads as a bug in the tap.

    Units: samples throughout. Capacity is a sample count per channel, and the caller is what decides
    it -- this class holds no policy about how long a window is worth keeping.

    Deliberately not handled, and none of these is an oversight:
    - **No resampling.** Samples come out at whatever rate they went in; `getSampleRate()` is
      published so a reader can turn a duration into a sample count itself.
    - **No channel selection.** A reader gets the mono average or nothing. What channel a trigger
      should fire on has no consumer yet, and deciding it now would be a guess.
    - **No timestamps, and no "how much is new since I last read".** A reader that wants to know
      whether anything moved can compare successive reads; nothing here tracks per-reader state,
      which is what keeps it multi-reader.
    - **No overflow or dropout reporting.** A tap that is not read often enough simply shows a later
      window; that is what a scope does.
*/
class AudioTap
{
public:
    AudioTap() = default;

    /**
        Allocates the ring on the first call and publishes the sample rate.

        Message thread / prepareToPlay only -- the first call allocates. **Later calls do not
        reallocate**: `numChannels` and `capacityPerChannel` are honoured only on the first call and
        asserted to be unchanged afterwards, so the buffer a concurrent reader is inside can never
        move. A later call stores the new sample rate and returns.

        Size the capacity for the highest sample rate worth supporting rather than for the incoming
        one, since it is fixed from here on. The ring costs `channels * capacity * 4` bytes, which is
        kilobytes -- being tight buys nothing.

        The ring is zero-filled by the first call, so a reader that runs before any audio has been
        pushed sees silence rather than uninitialised memory.

        @param numChannels        How many channels the ring stores. Must be >= 1.
        @param capacityPerChannel Ring length per channel, in samples. Must be >= 1.
        @param sampleRate         The rate samples will arrive at, republished on every call.
    */
    void prepare(int numChannels, int capacityPerChannel, double sampleRate);

    /**
        Appends one block to the ring and advances the write position.

        **Audio thread only, and there may be exactly one caller.** Allocation-free, lock-free and
        wait-free: it is two `memcpy`s per channel and one atomic store.

        Does nothing until `prepare()` has run. If `numChannels` is fewer than the tap was prepared
        for, the last supplied channel is duplicated into the remaining rows -- so the mono average
        stays the average of what was actually supplied rather than being diluted by stale rows. A
        mismatch is asserted, since the one producer is expected to match its own `prepare()`.

        A block longer than the ring is not an error: only its most recent `capacity` samples are
        retained, and the write position still advances by the full length.

        @param channelData Pointers to `numChannels` blocks of `numSamples` floats.
        @param numChannels How many channel pointers `channelData` holds.
        @param numSamples  How many samples each channel pointer holds.
    */
    void push(const float* const* channelData, int numChannels, int numSamples) noexcept;

    /**
        Copies the most recent `numSamples`, averaged across channels, into `destination`.

        Safe from any thread, concurrently with `push()` and with other readers. Allocation-free.

        **Returns false when the writer lapped the reader mid-copy**, which is normal rather than an
        error: it means the copy would have been torn, so `destination` holds nothing worth drawing
        and the caller should keep the frame it already had. Returns false without touching
        `destination` for a request that can never be served -- a non-positive `numSamples`, one
        larger than the capacity, or a read before `prepare()` has ever run.

        Before enough audio has been pushed to fill the request, the samples that do not exist yet
        come back as silence at the START of `destination`, since that is where the oldest of the
        requested window sits.

        @param destination Buffer of at least `numSamples` floats, written on success only.
        @param numSamples  How many samples to copy. Must be in 1..getCapacityPerChannel().
        @returns           True if `destination` holds a coherent window; false if it was not written.
    */
    [[nodiscard]] bool readLatestMono(float* destination, int numSamples) const noexcept;

    /**
        Whether a copy of `numSamples` begun at write position `before` is still coherent now that
        the write position has reached `after`.

        The rule `readLatestMono()` ends on, exposed because it is the whole of the tearing
        protocol and a test cannot otherwise reach it: the check happens inside one call, so no
        single-threaded test can interleave a push into the middle of a read, and a threaded one
        could only ever hit the boundary by luck. Pinning the rule directly is what keeps the
        boundary from drifting by one sample unnoticed.

        The writer may advance during a copy without invalidating it -- only far enough to have
        reached back into what was taken does. That slack is `capacity - numSamples`, which is zero
        when the whole ring is requested: then any write at all tears the copy.

        @param before             The write position observed before the copy.
        @param after              The write position observed after it.
        @param capacityPerChannel The ring's length per channel, in samples.
        @param numSamples         How many samples the copy took.
        @returns                  True if the copied window was never overwritten during the copy.
    */
    [[nodiscard]] static bool isReadStillValid(std::uint64_t before, std::uint64_t after,
                                               int capacityPerChannel, int numSamples) noexcept
    {
        return (after - before) <= (std::uint64_t) (capacityPerChannel - numSamples);
    }

    /** The rate the samples in the ring were captured at, or 0 before the first prepare(). */
    [[nodiscard]] double getSampleRate() const noexcept { return sampleRate.load(std::memory_order_acquire); }

    /** Ring length per channel in samples, or 0 before the first prepare(). Fixed once set. */
    [[nodiscard]] int getCapacityPerChannel() const noexcept { return capacity.load(std::memory_order_acquire); }

    /** How many channels the ring stores, or 0 before the first prepare(). Fixed once set. */
    [[nodiscard]] int getNumChannels() const noexcept;

private:
    // Channel-major: channel c occupies [c * capacity, (c + 1) * capacity). Allocated by the first
    // prepare() and never resized, which is what lets a reader hold a pointer into it while
    // prepare() runs again on another thread.
    std::vector<float> ring;

    // Written before capacity's release store on the first prepare() and never again, so a reader
    // that has seen a non-zero capacity has necessarily seen this too.
    int channels = 0;

    // Doubles as the "is the ring allocated" flag, which is why it is the one the reader loads
    // first: it is stored with release ordering AFTER the allocation, so a reader observing a
    // non-zero value has observed a finished, zero-filled ring.
    std::atomic<int> capacity { 0 };

    // Its own atomic rather than part of the torn-read protocol: it changes only when the transport
    // is reconfigured, and a reader that catches the old value for one frame draws a window at a
    // very slightly wrong duration, which is not worth a retry.
    std::atomic<double> sampleRate { 0.0 };

    // A monotonic total of samples written per channel, never reset -- not an index. The ring slot
    // is this modulo capacity, so the counter doubles as the sequence number the read protocol
    // compares against. 64 bits so it cannot realistically wrap: at 192 kHz that is over a million
    // years.
    std::atomic<std::uint64_t> writePosition { 0 };
};
