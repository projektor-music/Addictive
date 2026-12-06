/*
  ==============================================================================

    MixConfigs.h
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Util/Constants.h"

//==============================================================================
/** How a modulation cell moves its destination. */
enum class ModulationMode { PM, FM, AM, RM };

/** How a unison cell weighs and pans its copies: Standard fades the middle copy or pair against the rest and pans neighbours to opposite sides, Tight fades copies by their distance from the middle and pans them flat-left to sharp-right. */
enum class UnisonStyle { Standard, Tight };

/** How a unison cell places its copies between its outermost pair. */
enum class UnisonSpacing { Linear, Exponential, InverseExponential, Random };

//==============================================================================
/** The mixer's ids, ranges and defaults. */
class MixConfigs
{
public:
    MixConfigs() = delete;

    /** Bits of one generator's output cables, bit N meaning slot M(N+1); ParameterScope::Mix. */
    static inline const juce::String generatorCablesID { "mix_generator_cables" };

    /** Enum[64], source * 8 + destination, ModulationMode. */
    static inline const juce::String cellModeID { "mix_cell_mode" };

    /** Float[64] x stride 4 of unison count, detune in percent of the cell's range, blend, spread. */
    static inline const juce::String unisonID { "mix_unison" };

    /** Enum[64], UnisonStyle per cell, default Standard. */
    static inline const juce::String unisonStyleID { "mix_unison_style" };

    /** Enum[64], UnisonSpacing per cell, default Linear. */
    static inline const juce::String unisonSpacingID { "mix_unison_spacing" };

    /** Int[64], semitones a full Detune reaches per cell, 1..48, default 1. */
    static inline const juce::String unisonRangeID { "mix_unison_range" };

    /** Bool[8]. */
    static inline const juce::String channelMuteID { "mix_channel_mute" };
    static inline const juce::String channelSoloID { "mix_channel_solo" };

    /** Percent, -100..100, default 0. */
    [[nodiscard]] static juce::String modAmountID(const int source, const int destination)
    {
        return "mix_mod_m" + juce::String(source + 1) + "_m" + juce::String(destination + 1);
    }

    /** Percent, -100..100, default 100 for channel 0 and 0 otherwise. */
    [[nodiscard]] static juce::String sendLevelID(const int slot, const int channel)
    {
        return "mix_send_m" + juce::String(slot + 1) + "_ch" + juce::String(channel + 1);
    }

    /** Decibels, -60..6, default 0, skew centre -6. */
    [[nodiscard]] static juce::String channelVolumeID(const int channel) { return channelID(channel, "volume"); }

    /** -100 full left to 100 full right, default 0. */
    [[nodiscard]] static juce::String channelPanID(const int channel) { return channelID(channel, "pan"); }

    /** Percent, 0 mono to 200, default 100. */
    [[nodiscard]] static juce::String channelWidthID(const int channel) { return channelID(channel, "width"); }

    /** The mode `cell` runs in: an FM cell on the diagonal runs as PM, since FM feeding itself stalls into DC. */
    [[nodiscard]] static ModulationMode runningMode(const int cell, const ModulationMode stored) noexcept
    {
        const bool self = cell / Constants::matrixSlotCount == cell % Constants::matrixSlotCount;

        return self && stored == ModulationMode::FM ? ModulationMode::PM : stored;
    }

    /** What a matrix slot is called, 0-based. */
    [[nodiscard]] static juce::String slotName(const int slot) { return "M" + juce::String(slot + 1); }

    /** What a mixer channel is called, 0-based. */
    [[nodiscard]] static juce::String channelName(const int channel) { return "Channel " + juce::String(channel + 1); }

    static inline float levelMin = -100.0f, levelMax = 100.0f, levelStep = 0.1f;
    static inline float volumeMinDb = -60.0f, volumeMaxDb = 6.0f, volumeStepDb = 0.01f, volumeCentreDb = -6.0f;
    static inline float widthMin = 0.0f, widthMax = 200.0f, widthDefault = 100.0f;

    /** The lanes of a unison element, and the largest number any of them holds. */
    static constexpr int unisonLaneCount = 4;
    static constexpr int unisonCountLane = 0, unisonDetuneLane = 1, unisonBlendLane = 2, unisonSpreadLane = 3;
    static constexpr float unisonLaneMax = 1200.0f;

    /** Lane ranges and defaults; count is 1..16, detune 0..100 % of Range, blend and spread in percent. */
    static constexpr float unisonCountDefault = 1.0f;
    static constexpr float unisonDetuneMax = 100.0f, unisonDetuneDefault = 20.0f;
    static constexpr float unisonBlendMax = 100.0f, unisonBlendDefault = 80.0f;
    static constexpr float unisonSpreadMax = 100.0f, unisonSpreadDefault = 50.0f;

    /** Range's bounds and default, in whole semitones. */
    static constexpr int unisonRangeMin = 1, unisonRangeMax = 48, unisonRangeDefault = 1;

    /** Detune's control skew: half the travel is a quarter of the range, the square law Serum 2 and Vital use. */
    static constexpr float unisonDetuneSkew = 0.5f;

    /** How many cells the matrix's modulation half holds. */
    static constexpr int cellCount = Constants::matrixSlotCount * Constants::matrixSlotCount;

private:
    [[nodiscard]] static juce::String channelID(const int channel, const char* name)
    {
        return "mix_ch" + juce::String(channel + 1) + "_" + name;
    }
};
