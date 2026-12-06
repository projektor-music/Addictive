/*
  ==============================================================================

    ModTargetPath.cpp
    Created: 29 Oct 2026 9:09:52pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ModTargetPath.h"

#include "Core/Parameters/EffectConfigs.h"
#include "Core/Parameters/MixConfigs.h"

//==============================================================================

namespace
{
    /** Where the amp envelope's numbers start, and so where a generator's first run ends. */
    constexpr int ampEnvelopeBase = (int) ModTarget::AmpEnv_Attack;

    /** Where LFO 1's numbers start, and so where the envelope's end. */
    constexpr int lfoBase = (int) ModTarget::Lfo1_Rate;
}

//==============================================================================

const juce::StringArray& ModTargetPath::topFolders()
{
    static const juce::StringArray folders { "Generate", "Mix", "Effect", "Assign", "Modulation" };

    return folders;
}

int ModTargetPath::effectSlotOf(const ModTarget target)
{
    for (int slot = 0; slot < EffectConfigs::slotCount; ++slot)
    {
        const int base = ModulationTargets::effectInstanceBase(slot);

        if ((int) target >= base && (int) target < base + ModulationTargets::effectInstanceStride)
            return slot;
    }

    return -1;
}

juce::String ModTargetPath::stripParent(const juce::String& name, const juce::String& parent)
{
    return name.startsWith(parent + " ") ? name.substring(parent.length() + 1) : name;
}

std::vector<ModTargetPath::Level> ModTargetPath::of(const ModTarget target, const ModulationUiState& state,
                                                    const std::vector<LiveCable>& cables)
{
    // An Assign target is named after its card, so it goes through cardLabel() rather than the router.
    if (ModulationTargets::isAmountTarget(target))
    {
        const auto base = ModulationTargets::baseTargetOf(target);

        return { { "Assign" }, { cardLabel(base, state, cables).replace("\n", " ") }, { "Amount" } };
    }

    if (ModulationTargets::isDepthTarget(target))
    {
        const auto base = ModulationTargets::depthBaseTargetOf(target);
        const auto* description = ModulationUiState::findSource(ModulationTargets::depthSourceOf(target));
        const int occurrence = ModulationTargets::depthOccurrenceOf(target);

        return { { "Assign" },
                 { cardLabel(base, state, cables).replace("\n", " ") },
                 { (description != nullptr ? description->name : juce::String()) + " Depth"
                     + (occurrence > 0 ? " #" + juce::String(occurrence + 1) : juce::String()) } };
    }

    const auto name = state.getRouter().targetName(target);

    if (const int generator = ModulationTargets::generatorOf(target); generator >= 0)
    {
        const int number = (int) ModulationTargets::firstGeneratorTargetOf(target);
        const auto folder = "Overtone Generator " + juce::String(generator + 1);
        const auto leaf = stripParent(name, "Osc " + juce::String(generator + 1));

        if (number < ampEnvelopeBase)
            return { { "Generate" }, { folder }, { leaf } };

        const auto insert = "Insert " + juce::String((number - (int) ModTarget::Osc1_InsertBase)
                                                     / ModulationTargets::insertTargetStride + 1);

        return { { "Generate" }, { folder }, { "Inserts", false }, { insert }, { stripParent(leaf, insert) } };
    }

    const int number = (int) target;

    if (number >= ModulationTargets::mixerTargetBase)
    {
        const int channelBase = (int) ModulationTargets::channelTarget(0, 0);

        // One folder per matrix row, so a row's sixteen cells sit together rather than among all 128.
        if (number < channelBase)
        {
            const int index = number - ModulationTargets::mixerTargetBase;
            const auto row = MixConfigs::slotName((index % MixConfigs::cellCount) / Constants::matrixSlotCount);

            return { { "Mix" }, { "Matrix" }, { row }, { stripParent(name, row) } };
        }

        const auto channel = MixConfigs::channelName((number - channelBase) / 8);

        return { { "Mix" }, { channel }, { stripParent(name, channel) } };
    }

    if (number < lfoBase)
        return { { "Modulation" }, { "Amp Envelope" }, { stripParent(name, "Amp Envelope") } };

    if (number < (int) ModTarget::Osc1_InsertBase)
        return { { "Modulation" }, { "LFO 1" }, { stripParent(name, "LFO 1") } };

    if (number < ModulationTargets::lfoTargetBase)
    {
        const auto env = "Env " + juce::String((number - ModulationTargets::envelopeTargetBase)
                                               / ModulationTargets::envelopeTargetStride + 1);

        return { { "Modulation" }, { env }, { stripParent(name, env) } };
    }

    if (number < ModulationTargets::effectTargetBase)
    {
        const auto lfo = "LFO " + juce::String((number - ModulationTargets::lfoTargetBase)
                                               / ModulationTargets::lfoTargetStride + 2);

        return { { "Modulation" }, { lfo }, { stripParent(name, lfo) } };
    }

    for (const auto& cable : cables)
    {
        const std::pair<ModTarget, const char*> leaves[] { { cable.sourceGain, "Source Gain" },
                                                           { cable.destinationGain, "Destination Gain" },
                                                           { cable.mute, "Mute" },
                                                           { cable.solo, "Solo" } };

        for (const auto& [cableTarget, leaf] : leaves)
            if (cableTarget == target)
                return { { "Effect" }, { "Cables", false }, { cable.name }, { leaf } };
    }

    const int slot = effectSlotOf(target);
    const auto instance = slot >= 0 ? EffectConfigs::instanceName(slot) : juce::String();

    return { { "Effect" }, { instance }, { stripParent(name, instance) } };
}

juce::String ModTargetPath::cardLabel(const ModTarget target, const ModulationUiState& state,
                                      const std::vector<LiveCable>& cables)
{
    const auto levels = of(target, state, cables);

    if (ModulationTargets::isAmountTarget(target))
        return cardLabel(ModulationTargets::baseTargetOf(target), state, cables) + "\n" + levels.back().text;

    if (ModulationTargets::isDepthTarget(target))
        return cardLabel(ModulationTargets::depthBaseTargetOf(target), state, cables) + "\n" + levels.back().text;

    juce::StringArray lines;

    for (size_t index = 1; index < levels.size(); ++index)
        if (levels[index].onLabel)
            lines.add(levels[index].text);

    return lines.joinIntoString("\n");
}
