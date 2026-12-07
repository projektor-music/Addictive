/*
  ==============================================================================

    MixerEngine.h
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <array>
#include <atomic>
#include <cmath>
#include <utility>
#include <vector>

#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/MixConfigs.h"
#include "Core/Util/Constants.h"

#include "Mix/MixerTopology.h"
#include "Modulation/ModulatedRead.h"
#include "Modulation/ModulationRouter.h"

//==============================================================================
/**
    The per-voice stage from generators to the stereo buses.

    prepare() is off the audio thread; the rest is audio thread and allocates nothing.
*/
class MixerEngine
{
public:
    /** Every reference must outlive this. */
    MixerEngine(DomainStateRegistry& domainState, ModulationRouter& router);

    /** Stores the sample rate. */
    void prepare(double sampleRate);

    /** Empties the channels and reads this segment's cables. */
    void beginSegment() noexcept;

    /** Empties the slots for `voice`, at `fundamentalHz`, and resolves its live cells for this segment. */
    void beginVoice(int voice, double fundamentalHz = 440.0) noexcept;

    /** Whether a PM or FM cell is live this voice, so its slots must render in `slotOrder()`. */
    [[nodiscard]] bool hasPhaseCells() const noexcept { return phaseCount > 0; }

    /** This voice's slots, sources before destinations. */
    [[nodiscard]] const std::array<int, Constants::matrixSlotCount>& slotOrder(int voice) const noexcept
    {
        return topologies[(size_t) voice].result.order;
    }

    /** Zeroes every slot before a slot-order walk, so one with no generators modulates as silence. */
    void beginSlotWalk(int numSamples) noexcept;

    /** Whether `slot` is heard through a cell of count 1 or a live modulator. */
    [[nodiscard]] bool slotIsHeard(int slot) const noexcept { return (baseSlots & (1 << slot)) != 0; }

    /** Computes `slot`'s phase offset from the slots walked so far; the buffer, or nullptr when no PM or FM cell into it is live. */
    [[nodiscard]] const double* beginSlot(int voice, int slot, int numSamples) noexcept;

    /** `slot`'s cycle group this voice, or -1 when it is in no cycle. */
    [[nodiscard]] int slotGroup(int voice, int slot) const noexcept
    {
        return topologies[(size_t) voice].result.group[(size_t) slot];
    }

    /** Computes one sample of a group member's phase offset and returns it; never null, so the member stays on the modulated kernel. */
    [[nodiscard]] const double* beginSlotSample(int voice, int slot, int s) noexcept;

    /** Adds one rendered sample into `slot` of a group. */
    void addToSlotSample(int slot, int s, double sample) noexcept;

    /** Multiplies one sample of a group member by its live AM and RM cells. */
    void finishSlotSample(int voice, int slot, int s) noexcept;

    /** Adds rendered `samples` into `slot` of a slot-order walk. */
    void addToSlot(int slot, const double* samples, int numSamples) noexcept;

    /** Multiplies `slot` by its live AM and RM cells, once its generators have rendered. */
    void finishSlot(int voice, int slot, int numSamples) noexcept;

    /** The offset `beginSlot()` left for `slot`, for its unison copies. */
    [[nodiscard]] const double* slotOffset(int slot) const noexcept
    {
        return (offsetSlots & (1 << slot)) != 0 ? slotOffsets[(size_t) slot].data() : nullptr;
    }

    /** Zeroes what feedback edges remember of `voice` and latches its cells' unison, as a note starts on it. */
    void resetVoice(int voice) noexcept;

    /** One bit per cell, slot * 8 + channel: which of `voice`'s output cells run copies. */
    [[nodiscard]] juce::uint64 unisonCells(int voice) const noexcept { return unison[(size_t) voice].cells; }

    /** How many copies `voice` latched for `cell`. */
    [[nodiscard]] int unisonCount(int voice, int cell) const noexcept { return unison[(size_t) voice].counts[(size_t) cell]; }

    /** The detune `voice` latched for one copy of `cell`. */
    [[nodiscard]] double unisonDetuneSemitones(int voice, int cell, int copy) const noexcept
    {
        return unison[(size_t) voice].copies[(size_t) cell][(size_t) copy].detuneSemitones;
    }

    /** The gain `voice` latched for one copy of `cell`. */
    [[nodiscard]] float unisonCopyGain(int voice, int cell, int copy) const noexcept
    {
        return unison[(size_t) voice].copies[(size_t) cell][(size_t) copy].gain;
    }

    /** Whether `generator` is cabled to `slot` now, including before the first segment. */
    [[nodiscard]] bool isCabledTo(int generator, int slot) const noexcept;

    /** Whether `generator`'s base voice is heard this segment, through a cell of count 1 or a live modulator. */
    [[nodiscard]] bool rendersBase(int generator) const noexcept { return (cables[(size_t) generator] & baseSlots) != 0; }

    /** Whether a unison `cell` reaches a sounding channel this segment. */
    [[nodiscard]] bool rendersCell(int voice, int cell) const noexcept;

    /** Empties the slot sum of the next copy. */
    void beginCopy() noexcept;

    /** Adds one generator's rendered copy to the slot sum. */
    void addCopy(const double* samples, int numSamples) noexcept;

    /** Modulates the slot sum and adds it to `cell`'s channel at the copy's gain and pan. */
    void finishCopy(int voice, int cell, int copy, int numSamples) noexcept;

    /** Adds `generator`'s mono `samples` into every slot its cables name. */
    void addGenerator(int generator, const double* samples, int numSamples) noexcept;

    /** Multiplies the voice's slots by their AM and RM cells, then sends them through the cells of count 1. */
    void sendVoice(int voice, int numSamples) noexcept;

    /** Takes the voice's channels through gain, width and pan into the channel sums. */
    void finishVoice(int voice, int numSamples) noexcept;

    /** Writes the channels into `buses`, two channels per bus, from `offset`. */
    void writeSegment(juce::AudioBuffer<float>& buses, int offset, int numSamples) noexcept;

    /** Peak of channel `channel` since the last call; message thread. */
    [[nodiscard]] float takePeak(int channel) noexcept;

    /** The left and right gains of `pan`, -1..1: a balance law, exactly 1 at the centre. */
    [[nodiscard]] static std::pair<float, float> balanceGains(const float pan) noexcept
    {
        return { juce::jmin(1.0f, 1.0f - pan), juce::jmin(1.0f, 1.0f + pan) };
    }

    /** Applies `width`, 0..2, to a stereo pair in place, mid and side, exactly unchanged at 1. */
    static void applyWidth(double& left, double& right, double width) noexcept;

    /** Whether channel `channel` sounds, given its mute, its solo and whether any solo is on. */
    [[nodiscard]] static bool channelSounds(const bool muted, const bool soloed, const bool anySolo) noexcept
    {
        return ! muted && (soloed || ! anySolo);
    }

    /** Copy `index` of `count`'s place in -1..1, evenly spaced; 0 for a count of 1. */
    [[nodiscard]] static float unisonPosition(int index, int count) noexcept;

    /** Copy `index` of `count`'s place in the detune range, -1..1, under `spacing`; `draw`, 0..1, places it under Random, and an odd count's middle copy stays at 0. */
    [[nodiscard]] static float unisonDetunePlace(int index, int count, UnisonSpacing spacing, float draw) noexcept;

    /** Copy `index` of `count`'s side, 1 right and -1 left: neighbours in detune order alternate from the flattest on the right, and an odd count's middle copy is 0. */
    [[nodiscard]] static float unisonSide(int index, int count) noexcept;

    /** Copy `index` of `count`'s gain at `blendPercent` under `style`, normalised so the copies' powers sum to 1: Standard fades the rest against the middle copy or pair as Blend falls, Tight fades copies by their distance from the middle as Blend rises. */
    [[nodiscard]] static float unisonGain(int index, int count, float blendPercent, UnisonStyle style) noexcept;

    /** A copy's left and right gains at `pan`, -1..1: equal power, exactly 1 and 1 in the centre, so a spread never changes loudness. */
    [[nodiscard]] static std::pair<float, float> unisonPanGains(float pan) noexcept;

    /** The depth of a full PM cell between two slots, in radians at the fundamental: Serum 2's PD, measured. */
    static constexpr double pmIndexAtFull = 16.0 * juce::MathConstants<double>::pi;

    /** The depth of a full PM cell from a slot into itself, in radians. */
    static constexpr double feedbackIndexAtFull = 1.2 * juce::MathConstants<double>::pi;

    /** How many of the note's own fundamentals a full FM cell deviates by, which gives a modulator at the note's pitch a full PM cell's index. */
    static constexpr double fmDeviationAtFull = pmIndexAtFull;

    /** A PM or FM cell's share of its full depth at `depth`, -1..1: the fourth power, keeping the sign. */
    [[nodiscard]] static double phaseCurve(const double depth) noexcept
    {
        const double squared = depth * depth;

        return std::copysign(squared * squared, depth);
    }

    /** A self cell's share of its full depth at `depth`, -1..1: the square, keeping the sign. */
    [[nodiscard]] static double feedbackCurve(const double depth) noexcept
    {
        return std::copysign(depth * depth, depth);
    }

    /** One sample's phase offset in cycles from PM source `modulator` at `depth`, -1..1. */
    [[nodiscard]] static double pmOffsetCycles(const double modulator, const double depth) noexcept
    {
        return modulator * phaseCurve(depth) * pmIndexAtFull / juce::MathConstants<double>::twoPi;
    }

    /** One sample's phase offset in cycles from a slot's own output `modulator` fed back at `depth`, -1..1. */
    [[nodiscard]] static double feedbackOffsetCycles(const double modulator, const double depth) noexcept
    {
        return modulator * feedbackCurve(depth) * feedbackIndexAtFull / juce::MathConstants<double>::twoPi;
    }

    /** One sample's phase advance in cycles from FM source `modulator` at `depth`, -1..1: a full cell deviates by fmDeviationAtFull fundamentals. */
    [[nodiscard]] static double fmAdvanceCycles(const double modulator, const double depth, const double fundamentalHz,
                                                const double sampleRate) noexcept
    {
        return modulator * phaseCurve(depth) * fmDeviationAtFull * fundamentalHz / sampleRate;
    }

    /** The largest magnitude a modulator reaches a cell with, since a generator's sum is unnormalised. */
    static constexpr double modulatorLimit = 8.0;

    /** `destination` ring-modulated by `modulator` at `depth`, -1..1; a negative depth negates the modulator. */
    [[nodiscard]] static double ringModulated(const double destination, const double modulator, const double depth) noexcept
    {
        return destination * ((1.0 - std::abs(depth)) + depth * modulator);
    }

    /** `destination` amplitude-modulated by `modulator` at `depth`, -1..1; a negative depth negates the modulator. */
    [[nodiscard]] static double amplitudeModulated(const double destination, const double modulator, const double depth) noexcept
    {
        const double amount = std::abs(depth);

        return destination * ((1.0 - amount) + 0.5 * amount + 0.5 * depth * modulator);
    }

    /** Whether `generator` has any cable, so an uncabled generator's render can be skipped. */
    [[nodiscard]] bool isCabled(int generator) const noexcept;

private:
    using Segment = std::array<double, Constants::modulationChunkSamples>;

    /** Where a modulation cell's source sample comes from. */
    enum class SourceRead : juce::uint8 { Current, Previous, SelfAverage };

    /** One live cell, as the sample walk reads it. */
    struct LiveCell
    {
        double depth = 0.0;
        int source = 0, destination = 0;
        SourceRead read = SourceRead::Current;
        ModulationMode mode = ModulationMode::AM;
    };

    /** The topology a voice last ran, kept so it recomputes only when its live edges change. */
    struct VoiceTopology
    {
        MixerTopology::Edges edges {};
        MixerTopology::Result result;
    };

    /** A slot's last two samples at the end of a segment, the latest first. */
    using SlotHistory = std::array<double, 2>;

    /** One copy's place, latched at voice start. */
    struct UnisonCopy
    {
        double detuneSemitones = 0.0;
        float gain = 1.0f, panLeft = 1.0f, panRight = 1.0f;
    };

    /** What a voice latched of the output cells at its start, so a change reaches the next note. */
    struct VoiceUnison
    {
        juce::uint64 cells = 0;
        std::array<juce::uint8, Constants::matrixSlotCount * Constants::matrixSlotCount> counts {};
        std::array<std::array<UnisonCopy, Constants::maxUnisonCount>,
                   Constants::matrixSlotCount * Constants::matrixSlotCount> copies {};
    };

    /** A voice's level on a channel, from the strip's decibels, with one conversion kept per voice and channel. */
    [[nodiscard]] float gainFor(int voice, int channel) noexcept;

    /** The source sample `cell` reads at sample `s`. */
    [[nodiscard]] double modulatorFor(const LiveCell& cell, int voice, int s) const noexcept;

    /** `sample` through AM or RM `cell`. */
    [[nodiscard]] double modulated(const LiveCell& cell, double sample, int voice, int s) const noexcept;

    /** The phase offset of `slot` at sample `s` from its live PM and FM cells, stepping its FM integral; `found` says whether any cell reads it. */
    [[nodiscard]] double phaseOffsetAt(int voice, int slot, int s, bool& found) noexcept;

    /** Reads which AM and RM cells are live for `voice`, ordering them and deciding which slots need a base render. */
    void resolveCells(int voice) noexcept;

    /** Walks the voice's slots in topological order, multiplying each by its live AM and RM cells. */
    void applyModulation(int voice, int numSamples) noexcept;

    std::array<Segment, Constants::matrixSlotCount> slots {};
    std::array<Segment, Constants::outputBusCount> channelLeft {}, channelRight {};
    std::array<std::array<ModulatedRead, Constants::outputBusCount>, Constants::matrixSlotCount> sendLevels {};
    std::array<ModulatedRead, Constants::outputBusCount> channelVolume {}, channelPan {}, channelWidth {}, channelMute {}, channelSolo {};
    std::array<Segment, Constants::outputBusCount> voiceChannel {};
    std::array<std::array<float, Constants::outputBusCount>, Constants::maxVoices> gainDb {};
    std::array<std::array<float, Constants::outputBusCount>, Constants::maxVoices> gainValue {};
    std::array<bool, Constants::outputBusCount> sounding {};
    std::array<std::atomic<float>, Constants::outputBusCount> peaks {};
    std::array<juce::uint8, Constants::generatorSlotCount> cables {};
    std::array<std::array<ModulatedRead, Constants::matrixSlotCount>, Constants::matrixSlotCount> modAmounts {};
    std::array<ModulationMode, Constants::matrixSlotCount * Constants::matrixSlotCount> cellModes {};
    std::array<VoiceTopology, Constants::maxVoices> topologies {};
    std::array<std::array<SlotHistory, Constants::matrixSlotCount>, Constants::maxVoices> histories {};
    std::array<LiveCell, Constants::matrixSlotCount * Constants::matrixSlotCount> live {}, phaseCells {};
    std::array<Segment, Constants::matrixSlotCount> slotOffsets {};
    std::array<std::array<double, Constants::matrixSlotCount>, Constants::maxVoices> fmIntegrals {};
    // On the heap, since a processor is often held on a stack and these run to hundreds of kilobytes.
    std::vector<VoiceUnison> unison;
    Segment copySum {};
    std::array<Segment, Constants::outputBusCount> copyLeft {}, copyRight {};

    // Which slots this voice and which channels this segment have written, so an empty one costs nothing.
    int slotsInUse = 0;
    int channelsInUse = 0;
    int liveCount = 0;
    int phaseCount = 0;
    int offsetSlots = 0;
    double voiceFundamentalHz = 440.0;

    // This voice's channels holding sends and copies, and the slots whose base render is heard.
    int voiceChannels = 0;
    int voiceCopyChannels = 0;
    int baseSlots = 0xff;
    bool copyInUse = false;

    DomainStateRegistry::Handle cablesHandle, cellModesHandle, unisonHandle, unisonStyleHandle, unisonSpacingHandle,
                                unisonRangeHandle;
    DomainStateRegistry& domainState;
    double sampleRate = 44100.0;

    // Random spacing's draws, reseeded in prepare() so a render repeats.
    juce::Random unisonRandom;
};
