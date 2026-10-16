/*
  ==============================================================================

    EffectParameterSpecs.h
    Created: 17 Oct 2026 12:10:59am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/EffectConfigs.h"
#include "Core/Parameters/ParameterFormats.h"

#include <vector>

//==============================================================================
/** One effect parameter's declaration; one table per type, in a frozen order that modulation targets index. */
struct EffectParameterSpec
{
    /** The ID suffix: "decay" -> "reverb3_decay". */
    juce::String key;
    /** The display suffix: "Decay" -> "Reverb 3 Decay". */
    juce::String name;
    ParameterFormats::Unit unit;
    float min;
    float max;
    float step;
    /** EffectParameterSpecs::noSkew for a linear range. */
    float skewCentre;
    float defaultValue;
    /** A 0..1 value shown in the instance's DelayTimeMode. */
    bool isDelayTime = false;
};

//==============================================================================
/**
    Every effect type's parameter table, compact-face list and parameter IDs.

    The single source every effect reads its ranges from. Each table's order is frozen, because
    modulation targets index a row by its position.
*/
class EffectParameterSpecs
{
public:
    /** Nothing to construct: this type is a named scope for shared declarations, not an object. */
    EffectParameterSpecs() = delete;

    static constexpr float noSkew = -1.0e9f;

    /** `type`'s table in its frozen order; empty for Audio In, Audio Out and None. Built on first call, so first call from the message thread. */
    [[nodiscard]] static const std::vector<EffectParameterSpec>& specsFor(EffectType type);

    /** Indices into specsFor(type) shown on the compact face, in reading order (left-right, top-bottom). */
    [[nodiscard]] static const std::vector<int>& faceParametersFor(EffectType type);

    /** The index of `key` in specsFor(type), or -1. */
    [[nodiscard]] static int indexOf(EffectType type, const juce::String& key);

    /** "reverb3_decay" for slot reverb set 2 and index of "decay". */
    [[nodiscard]] static juce::String parameterId(int slot, int index);

    /** "Reverb 3 Decay". */
    [[nodiscard]] static juce::String parameterName(int slot, int index);

    /** "reverb3_out1_c4" (output) or "reverb3_in1_c4" (input); node and cable 0-based in, 1-based in the ID. */
    [[nodiscard]] static juce::String cableGainId(int slot, bool isOutput, int node, int cable);

    /** "Reverb 3 Cable 4 Volume", "Compressor 1 Sidechain Cable 2 Gain", "Audio In Cable 1 Volume". */
    [[nodiscard]] static juce::String cableGainName(int slot, bool isOutput, int node, int cable);

    /** "" for a type's only node on that side, else "Main" / "Sidechain" for the compressor's inputs. */
    [[nodiscard]] static juce::String nodeName(EffectType type, bool isOutput, int node);

    // The cable-gain range, shared by every cable end.
    static constexpr float cableGainMinDb = -60.0f, cableGainMaxDb = 6.0f, cableGainStepDb = 0.01f;
    static constexpr float cableGainCentreDb = -12.0f, cableGainDefaultDb = 0.0f;
};
