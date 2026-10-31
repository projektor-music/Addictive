/*
  ==============================================================================

    EffectConfigs.h
    Created: 16 Oct 2026 11:49:05pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Util/Constants.h"

#include <array>
#include <functional>
#include <vector>

//==============================================================================
/** Every effect type, numbered once and frozen: a saved patch stores these numbers. */
enum class EffectType : int
{
    None       = 0,
    AudioIn    = 1,
    AudioOut   = 2,
    Reverb     = 3,
    Delay      = 4,
    Distortion = 5,
    Eq         = 6,
    Compressor = 7,
    Chorus     = 8,
    Filter     = 9
};

/** The reverb's frozen mode numbers; a saved patch stores them. */
enum class ReverbMode     : int { Room, Chamber, Hall, Plate, Cathedral, Ambient, Shimmer, Gated, Reverse };
/** The delay's frozen mode numbers; a saved patch stores them. */
enum class DelayMode      : int { Stereo, Wide, PingPong, Dual, MidSide, Diffuse };
/** The delay's frozen time-mode numbers, stored in its option; a saved patch stores them. */
enum class DelayTimeMode  : int { Milliseconds, Synced, Samples, Frequency };
/** The distortion's frozen mode numbers; a saved patch stores them. */
enum class DistortionMode : int { Tube, Tape, Diode, Overdrive, Distortion, Fuzz, SoftClip, HardClip, Asymmetric, Rectify, Wavefold, SineFold };
/** The compressor's frozen mode numbers; a saved patch stores them. */
enum class CompressorMode : int { Clean, Glue, Fet, Opto };
/** The compressor's frozen detector-source numbers, stored in its option; a saved patch stores them. */
enum class DetectorSource : int { Internal, Sidechain, Both };
/** The chorus's frozen mode numbers; a saved patch stores them. */
enum class ChorusMode     : int { Classic, Ensemble, Dimension, Multi };
/** The filter's frozen type numbers, stored in its mode; a saved patch stores them. */
enum class FilterType     : int { LowPass, HighPass, BandPass, Notch, Peak };
/** The filter's frozen slope numbers, stored in its option; new slopes are appended so a saved patch keeps its numbers. */
enum class FilterSlope    : int { Slope12, Slope24, Slope6, Slope18, Slope36, Slope48 };
/** An EQ band's frozen type numbers; a saved patch stores them. */
enum class EqBandType     : int { Bell, LowShelf, HighShelf, LowCut, HighCut, Notch, BandPass, TiltShelf };
/** An EQ band's frozen slope numbers; a saved patch stores them. */
enum class EqSlope        : int { Slope6, Slope12, Slope24, Slope36, Slope48 };
/** An EQ band's frozen channel-placement numbers; a saved patch stores them. */
enum class EqPlacement    : int { Stereo, Left, Right, Mid, Side };

/** One effect type's fixed facts. */
struct EffectTypeInfo
{
    EffectType type;
    /** The parameter-ID prefix, e.g. "reverb" -> "reverb3_decay". */
    const char* idPrefix;
    /** The name shown to the user, e.g. "Reverb". */
    const char* displayName;
    /** How many parameter sets the type pre-allocates. */
    int instanceCap;
    /** 0 for Audio In. */
    int inputNodes;
    /** 0 for Audio Out. */
    int outputNodes;
    /** False for Audio In / Audio Out. */
    bool userAddable;
    /** The fx_mode default for this type. */
    int defaultMode;
    /** The fx_option default for this type. */
    int defaultOption;
};

/** The type table and slot sum EffectConfigs forwards to; read them through EffectConfigs. */
namespace EffectConfigsDetail
{
    // Outside the class because a static data member's initialiser cannot call a member function of
    // its own still-incomplete class, and slotCount is computed from this table.
    inline constexpr std::array<EffectTypeInfo, 9> types {{
        { EffectType::AudioIn,    "audioIn",  "Audio In",   Constants::outputBusCount,    0, 1, false, 0, 0 },
        { EffectType::AudioOut,   "audioOut", "Audio Out",  1,                            1, 0, false, 0, 0 },
        { EffectType::Reverb,     "reverb",   "Reverb",     Constants::effectInstanceCap, 1, 1, true, (int) ReverbMode::Hall, 0 },
        { EffectType::Delay,      "delay",    "Delay",      Constants::effectInstanceCap, 1, 1, true, (int) DelayMode::Stereo, (int) DelayTimeMode::Milliseconds },
        { EffectType::Distortion, "dist",     "Distortion", Constants::effectInstanceCap, 1, 1, true, (int) DistortionMode::Tube, 0 },
        { EffectType::Eq,         "eq",       "EQ",         Constants::effectInstanceCap, 1, 1, true, 0, 0 },
        { EffectType::Compressor, "comp",     "Compressor", Constants::effectInstanceCap, 2, 1, true, (int) CompressorMode::Clean, (int) DetectorSource::Internal },
        { EffectType::Chorus,     "chorus",   "Chorus",     Constants::effectInstanceCap, 1, 1, true, (int) ChorusMode::Classic, 4 },
        { EffectType::Filter,     "filter",   "Filter",     Constants::effectInstanceCap, 1, 1, true, (int) FilterType::LowPass, (int) FilterSlope::Slope12 },
    }};

    /** The sum of every type's instanceCap. */
    [[nodiscard]] constexpr int computeSlotCount() noexcept
    {
        int count = 0;

        for (const auto& row : types)
            count += row.instanceCap;

        return count;
    }
}

//==============================================================================
/**
    The effects set's fixed layout: its types, the slot each instance occupies, and the patch's
    domain-state entries.

    A slot is an identity, never a position: each type owns a contiguous run of slots, one per
    parameter set, so a slot is the type's first slot plus the set index.
*/
class EffectConfigs
{
public:
    /** Nothing to construct: this type is a named scope for shared declarations, not an object. */
    EffectConfigs() = delete;

    /** The compressor's main + sidechain. */
    static constexpr int maxInputNodes  = 2;
    static constexpr int maxOutputNodes = 1;
    static constexpr int cablesPerNode  = Constants::effectCablesPerNode;
    static constexpr int eqBandCount    = 8;
    /** Type, slope, placement, enabled. */
    static constexpr int eqBandLaneCount = 4;
    static constexpr int eqBandTypeLane = 0, eqBandSlopeLane = 1, eqBandPlacementLane = 2, eqBandEnabledLane = 3;

    /** The type table, in slot order; Audio In and Audio Out first. */
    static constexpr const std::array<EffectTypeInfo, 9>& types = EffectConfigsDetail::types;

    /** The info row for `type`; Audio In's row for None or an unknown value, which no caller passes on purpose. */
    [[nodiscard]] static constexpr const EffectTypeInfo& info(EffectType type) noexcept
    {
        for (const auto& row : EffectConfigsDetail::types)
            if (row.type == type)
                return row;

        return EffectConfigsDetail::types[0];
    }

    /** The first slot `type` owns. */
    [[nodiscard]] static constexpr int firstSlot(EffectType type) noexcept
    {
        int slot = 0;

        for (const auto& row : EffectConfigsDetail::types)
        {
            if (row.type == type)
                return slot;

            slot += row.instanceCap;
        }

        return 0;
    }

    /** The sum of every type's instanceCap. */
    [[nodiscard]] static constexpr int computeSlotCount() noexcept { return EffectConfigsDetail::computeSlotCount(); }

    /** How many slots exist across every type: 65 in the demo. */
    static constexpr int slotCount = EffectConfigsDetail::computeSlotCount();

    /** The type owning `slot`, or None out of range. */
    [[nodiscard]] static constexpr EffectType typeOfSlot(int slot) noexcept
    {
        if (slot < 0)
            return EffectType::None;

        for (const auto& row : EffectConfigsDetail::types)
        {
            if (slot < row.instanceCap)
                return row.type;

            slot -= row.instanceCap;
        }

        return EffectType::None;
    }

    /** `slot`'s 0-based set index within its type, or -1 out of range. */
    [[nodiscard]] static constexpr int setOfSlot(int slot) noexcept
    {
        if (slot < 0)
            return -1;

        for (const auto& row : EffectConfigsDetail::types)
        {
            if (slot < row.instanceCap)
                return slot;

            slot -= row.instanceCap;
        }

        return -1;
    }

    /** The slot of `type`'s set `set` (0-based), or -1 out of range. */
    [[nodiscard]] static constexpr int slotOf(EffectType type, int set) noexcept
    {
        if (type == EffectType::None || set < 0 || set >= info(type).instanceCap)
            return -1;

        return firstSlot(type) + set;
    }

    /** The slot Audio In for bus `bus` (0-based) occupies. */
    [[nodiscard]] static constexpr int audioInSlot(int bus) noexcept { return slotOf(EffectType::AudioIn, bus); }

    /** The slot Audio Out occupies. */
    [[nodiscard]] static constexpr int audioOutSlot() noexcept { return slotOf(EffectType::AudioOut, 0); }

    /** "Reverb 2", or "Audio In" / "Audio Out" for those types (bus number appended only when outputBusCount > 1); empty out of range. */
    [[nodiscard]] static juce::String instanceName(int slot)
    {
        const auto type = typeOfSlot(slot);

        if (type == EffectType::None)
            return {};

        const juce::String name { info(type).displayName };

        if (type == EffectType::AudioOut || (type == EffectType::AudioIn && Constants::outputBusCount <= 1))
            return name;

        return name + " " + juce::String(setOfSlot(slot) + 1);
    }

    /** `slot`'s parameter-ID stem, 1-based: "reverb2", "audioIn1", "audioOut1"; empty out of range. */
    [[nodiscard]] static juce::String instanceStem(int slot)
    {
        const auto type = typeOfSlot(slot);

        if (type == EffectType::None)
            return {};

        return juce::String(info(type).idPrefix) + juce::String(setOfSlot(slot) + 1);
    }

    /** How many cable rows the cable entry holds: every output-node cable slot in the patch. */
    static constexpr int maxCables = slotCount * maxOutputNodes * cablesPerNode;

    static_assert(slotCount == 65 && maxCables == 520,
                  "both numbers shape saved state, so a cap change must be a deliberate edit here");

    /** Index of one output cable slot in the mute and solo entries. */
    [[nodiscard]] static constexpr int outputCableIndex(int slot, int node, int cable) noexcept
    {
        return (slot * maxOutputNodes + node) * cablesPerNode + cable;
    }

    // Domain-state entry IDs, all ParameterScope::Effects.
    /** Bool [slotCount]. */
    static inline const juce::String occupiedID  { "fx_occupied" };
    /** Float [slotCount] x stride 2 (x, y), canvas units. */
    static inline const juce::String positionID  { "fx_position" };
    /** Bool [slotCount]. */
    static inline const juce::String bypassID    { "fx_bypass" };
    /** Int [slotCount], meaning per type. */
    static inline const juce::String modeID      { "fx_mode" };
    /** Int [slotCount], meaning per type. */
    static inline const juce::String optionID    { "fx_option" };
    /** Float [maxCables] x stride 6, a live prefix. */
    static inline const juce::String cablesID    { "fx_cables" };
    /** Bool [slotCount * maxOutputNodes * cablesPerNode]. */
    static inline const juce::String cableMuteID { "fx_cable_mute" };
    /** Bool, same shape. */
    static inline const juce::String cableSoloID { "fx_cable_solo" };
    /** Int [eqCap * eqBandCount] x stride 4. */
    static inline const juce::String eqBandID    { "fx_eq_band" };
    /** Float [1] x stride 3 (panX, panY, zoom). */
    static inline const juce::String viewID      { "fx_view" };
    /** Bool [distortion instanceCap], on by default. */
    static inline const juce::String distDcFilterID { "fx_dist_dc" };
    /** Bool [distortion instanceCap], on by default. */
    static inline const juce::String distPreFilterID { "fx_dist_pre_filter" };
    /** Bool [distortion instanceCap], on by default. */
    static inline const juce::String distPostFilterID { "fx_dist_post_filter" };

    static constexpr int cableLaneCount = 6;
    static constexpr int cableSourceSlotLane = 0, cableSourceNodeLane = 1, cableSourceCableLane = 2;
    static constexpr int cableDestSlotLane = 3, cableDestNodeLane = 4, cableDestCableLane = 5;

    static constexpr int positionLaneCount = 2;
    static constexpr int viewLaneCount = 3;
    static constexpr int viewPanXLane = 0, viewPanYLane = 1, viewZoomLane = 2;

    static constexpr float positionLimit = 100000.0f;
    static constexpr float minZoom = 0.25f, maxZoom = 2.0f;

    /** Audio In's and Audio Out's default canvas positions. */
    static constexpr float audioInDefaultX = -420.0f, audioOutDefaultX = 420.0f;

    /** Canvas units between two stacked Audio Ins. */
    static constexpr float audioInStackGap = 36.0f;

    /** Half a 20-tall face, so the stack and Audio Out centre on the canvas rather than hang below it. */
    static constexpr float audioFaceCentreY = -10.0f;

    /** One entry declaration as plain data, converted by DomainStateConfigs. */
    struct EntrySpec
    {
        juce::String id;
        /** DomainStateConfigs::Kind as int: 0 Bool, 1 Int, 2 Float, 3 Enum. */
        int kind;
        int elementCount;
        int stride;
        float rangeMin;
        float rangeMax;
        std::function<float(int element, int lane)> defaultGenerator;
        /** -1 for all. */
        int defaultActiveCount;
        /** Whether changing it marks a preset modified; false for the canvas layout and view. */
        bool countsAsEdit = true;
    };

    /** The thirteen effects entries, in allocation order. */
    [[nodiscard]] static std::vector<EntrySpec> entrySpecs()
    {
        constexpr int boolKind = 0, intKind = 1, floatKind = 2;
        constexpr int cableSlotCount = slotCount * maxOutputNodes * cablesPerNode;
        const int eqCap = info(EffectType::Eq).instanceCap;
        const int distCap = info(EffectType::Distortion).instanceCap;

        const auto alwaysZero = [](int, int) { return 0.0f; };
        const auto alwaysOne = [](int, int) { return 1.0f; };

        // Every Audio In is always on the canvas, because each mixer channel feeds its own.
        const auto occupiedDefault = [](const int slot, int) {
            return (typeOfSlot(slot) == EffectType::AudioIn || slot == audioOutSlot()) ? 1.0f : 0.0f;
        };

        // The Audio Ins stack centred on Audio Out.
        const auto positionDefault = [](const int slot, const int lane) {
            if (typeOfSlot(slot) == EffectType::AudioIn)
                return lane == 0 ? audioInDefaultX
                                 : audioFaceCentreY + audioInStackGap * ((float) setOfSlot(slot) - 0.5f * (float) (Constants::outputBusCount - 1));

            if (slot == audioOutSlot())
                return lane == 0 ? audioOutDefaultX : audioFaceCentreY;

            return 0.0f;
        };

        const auto modeDefault = [](const int slot, int) { return (float) info(typeOfSlot(slot)).defaultMode; };
        const auto optionDefault = [](const int slot, int) { return (float) info(typeOfSlot(slot)).defaultOption; };

        // Only row 0 is live in a fresh patch: Audio In straight to Audio Out, cable slot 0 at both ends.
        const auto cableDefault = [](const int row, const int lane) {
            if (row != 0)
                return 0.0f;

            if (lane == cableSourceSlotLane)
                return (float) audioInSlot(0);

            return lane == cableDestSlotLane ? (float) audioOutSlot() : 0.0f;
        };

        const auto eqDefault = [](const int element, const int lane) { return eqBandDefault(element % eqBandCount, lane); };
        const auto viewDefault = [](int, const int lane) { return lane == viewZoomLane ? 1.0f : 0.0f; };

        return {
            { occupiedID,  boolKind,  slotCount, 1, 0.0f, 1.0f, occupiedDefault, -1 },
            { positionID,  floatKind, slotCount, positionLaneCount, -positionLimit, positionLimit, positionDefault, -1, false },
            { bypassID,    boolKind,  slotCount, 1, 0.0f, 1.0f, alwaysZero, -1 },
            { modeID,      intKind,   slotCount, 1, 0.0f, 63.0f, modeDefault, -1 },
            { optionID,    intKind,   slotCount, 1, 0.0f, 63.0f, optionDefault, -1 },
            { cablesID,    floatKind, maxCables, cableLaneCount, 0.0f, (float) slotCount, cableDefault, 1 },
            { cableMuteID, boolKind,  cableSlotCount, 1, 0.0f, 1.0f, alwaysZero, -1 },
            { cableSoloID, boolKind,  cableSlotCount, 1, 0.0f, 1.0f, alwaysZero, -1 },
            { eqBandID,    intKind,   eqCap * eqBandCount, eqBandLaneCount, 0.0f, 63.0f, eqDefault, -1 },
            { viewID,      floatKind, 1, viewLaneCount, -positionLimit, positionLimit, viewDefault, -1, false },
            { distDcFilterID, boolKind, distCap, 1, 0.0f, 1.0f, alwaysOne, -1 },
            { distPreFilterID, boolKind, distCap, 1, 0.0f, 1.0f, alwaysOne, -1 },
            { distPostFilterID, boolKind, distCap, 1, 0.0f, 1.0f, alwaysOne, -1 }
        };
    }

    /** The default of one EQ band lane: band 0 Low Cut, band 7 High Cut, the rest Bell; slope 12 dB; Stereo; disabled. */
    [[nodiscard]] static float eqBandDefault(int band, int lane) noexcept
    {
        switch (lane)
        {
            case eqBandTypeLane:
                if (band == 0)
                    return (float) EqBandType::LowCut;

                return band == eqBandCount - 1 ? (float) EqBandType::HighCut : (float) EqBandType::Bell;

            case eqBandSlopeLane:     return (float) EqSlope::Slope12;
            case eqBandPlacementLane: return (float) EqPlacement::Stereo;
            default:                  return 0.0f;
        }
    }
};
