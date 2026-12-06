/*
  ==============================================================================

    Randomization.cpp
    Created: 6 Dec 2026 8:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#include "Randomization.h"

#include "Core/Presets/PresetController.h"
#include "Core/Presets/PresetLibrary.h"
#include "Core/Presets/PresetSession.h"
#include "Core/Presets/PresetTarget.h"

//==============================================================================

MenuNode Randomization::folder(const Presets presets)
{
    MenuNode randomize { "Randomize", randomizeId, {} };
    randomize.keepOpenOnSelect = true;

    MenuNode vary { "Vary", {}, {} };

    for (const int percent : varyPercents)
    {
        MenuNode amount { juce::String(percent) + " %", varyIdPrefix + juce::String(percent), {} };
        amount.keepOpenOnSelect = true;
        vary.children.push_back(amount);
    }

    MenuNode folder { "Randomization", {}, { randomize, vary } };

    if (presets != Presets::None)
    {
        MenuNode preset { "Random Preset", randomPresetId, {} };
        preset.keepOpenOnSelect = true;
        preset.enabled = presets == Presets::Available;
        folder.children.push_back(preset);
    }

    return folder;
}

std::optional<float> Randomization::varyAmountOf(const juce::String& id)
{
    if (! id.startsWith(varyIdPrefix))
        return std::nullopt;

    return (float) id.fromFirstOccurrenceOf(varyIdPrefix, false, false).getIntValue() / 100.0f;
}

bool Randomization::hasPresets(const juce::String& folderPath)
{
    return ! PresetLibrary(PresetLibrary::userRoot(), folderPath).list().isEmpty();
}

bool Randomization::loadRandomPreset(PresetTarget& target, PresetSession& session, const juce::String& sessionKey, juce::Random& random)
{
    PresetController controller(target, PresetLibrary(PresetLibrary::userRoot(), target.getFolderPath()), session, sessionKey);
    const auto presets = controller.getLibrary().list();

    if (presets.isEmpty())
        return false;

    return controller.load(presets[random.nextInt(presets.size())]);
}

void Randomization::write(juce::RangedAudioParameter& parameter, const float normalised)
{
    parameter.beginChangeGesture();
    parameter.setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, normalised));
    parameter.endChangeGesture();
}

float Randomization::nudge(const float value, const float amount, juce::Random& random)
{
    return value + amount * (2.0f * random.nextFloat() - 1.0f);
}
