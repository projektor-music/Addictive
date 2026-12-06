/*
  ==============================================================================

    EffectRandomizer.cpp
    Created: 6 Dec 2026 6:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#include "EffectRandomizer.h"

#include "Core/Parameters/EffectParameterSpecs.h"
#include "Core/Parameters/ParameterRegistry.h"
#include "Core/Presets/PresetSession.h"
#include "Core/Randomization/Randomization.h"
#include "Effects/Canvas/EffectUi.h"
#include "Effects/Patch/EffectPresetTarget.h"
#include "Effects/Patch/EffectsPatch.h"

//==============================================================================

namespace
{
    /** `slot`'s APVTS parameter for table row `row`, or nullptr when it is not registered. */
    juce::RangedAudioParameter* parameterOf(ParameterRegistry& parameters, const int slot, const int row)
    {
        return parameters.getAudioProcessorValueTreeState().getParameter(EffectParameterSpecs::parameterId(slot, row));
    }
}

bool EffectRandomizer::perform(const juce::String& id, const int slot, EffectUiContext& context, juce::Random& random)
{
    if (id == Randomization::randomizeId)
    {
        randomize(slot, context.parameters, context.patch, random);
        return true;
    }

    if (const auto amount = Randomization::varyAmountOf(id))
    {
        vary(slot, *amount, context.parameters, random);
        return true;
    }

    if (id == Randomization::randomPresetId)
    {
        loadRandomPreset(slot, context, random);
        return true;
    }

    return false;
}

void EffectRandomizer::randomize(const int slot, ParameterRegistry& parameters, EffectsPatch& patch, juce::Random& random)
{
    const auto type = EffectConfigs::typeOfSlot(slot);
    const auto& table = EffectParameterSpecs::specsFor(type);

    // The mode first, so a type-conditioned draw below knows which mode it is drawing for.
    if (const auto modes = EffectUi::modeLabels(type); ! modes.empty())
        patch.setMode(slot, random.nextInt((int) modes.size()));

    const int mode = patch.getMode(slot);

    if (const auto options = EffectUi::optionLabels(type, mode); ! options.empty())
        patch.setOption(slot, EffectUi::optionValueForIndex(type, random.nextInt((int) options.size())));

    for (int row = 0; row < (int) table.size(); ++row)
    {
        auto* parameter = parameterOf(parameters, slot, row);

        if (parameter == nullptr || ! isRandomizable(table[(size_t) row].key))
            continue;

        float value = random.nextFloat();

        // A low pass wants its cutoff high and a high pass low, so neither draws a near-silent setting.
        if (type == EffectType::Filter && table[(size_t) row].key == "cutoff")
        {
            if (mode == (int) FilterType::LowPass)
                value = 0.5f + 0.5f * value;
            else if (mode == (int) FilterType::HighPass)
                value = 0.5f * value;
        }

        Randomization::write(*parameter, value);
    }
}

void EffectRandomizer::vary(const int slot, const float amount, ParameterRegistry& parameters, juce::Random& random)
{
    const auto& table = EffectParameterSpecs::specsFor(EffectConfigs::typeOfSlot(slot));

    for (int row = 0; row < (int) table.size(); ++row)
    {
        auto* parameter = parameterOf(parameters, slot, row);

        if (parameter == nullptr || ! isRandomizable(table[(size_t) row].key))
            continue;

        Randomization::write(*parameter, Randomization::nudge(parameter->getValue(), amount, random));
    }
}

bool EffectRandomizer::loadRandomPreset(const int slot, EffectUiContext& context, juce::Random& random)
{
    if (context.presetSession == nullptr)
        return false;

    EffectPresetTarget target(context.patch, context.parameters, context.domainState, slot);

    return Randomization::loadRandomPreset(target, *context.presetSession, PresetSession::effectKey(slot), random);
}

bool EffectRandomizer::hasPresets(const int slot)
{
    const auto folderPath = "Effects/" + juce::String(EffectConfigs::info(EffectConfigs::typeOfSlot(slot)).displayName);

    return Randomization::hasPresets(folderPath);
}

bool EffectRandomizer::isRandomizable(const juce::String& key)
{
    static const juce::StringArray levelRows { "mix", "output", "makeup", "autoGain", "gainScale" };

    return ! levelRows.contains(key);
}
