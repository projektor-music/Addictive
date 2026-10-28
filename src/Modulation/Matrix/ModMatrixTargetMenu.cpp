/*
  ==============================================================================

    ModMatrixTargetMenu.cpp
    Created: 28 Oct 2026 9:01:41pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ModMatrixTargetMenu.h"

#include <algorithm>
#include <set>

#include "Core/Parameters/EffectConfigs.h"

//==============================================================================

namespace
{
    /** Where the amp envelope's numbers start, and so where the generator's end. */
    constexpr int ampEnvelopeBase = (int) ModTarget::AmpEnv_Attack;

    /** Where LFO 1's numbers start, and so where the envelope's end. */
    constexpr int lfoBase = (int) ModTarget::Lfo1_Rate;
}

//==============================================================================

int ModMatrixTargetMenu::effectSlotOf(const ModTarget target)
{
    for (int slot = 0; slot < EffectConfigs::slotCount; ++slot)
    {
        const int base = ModulationTargets::effectInstanceBase(slot);

        if ((int) target >= base && (int) target < base + ModulationTargets::effectInstanceStride)
            return slot;
    }

    return -1;
}

juce::String ModMatrixTargetMenu::sectionOf(const ModTarget target)
{
    const int number = (int) target;

    if (number < ampEnvelopeBase)
        return "Overtone Generator";

    if (number < lfoBase)
        return "Amp Envelope";

    if (number < (int) ModTarget::Osc1_InsertBase)
        return "LFO 1";

    if (number < ModulationTargets::effectTargetBase)
        return "Insert " + juce::String((number - (int) ModTarget::Osc1_InsertBase) / ModulationTargets::insertTargetStride + 1);

    const int slot = effectSlotOf(target);

    return slot >= 0 ? EffectConfigs::instanceName(slot) : juce::String();
}

std::vector<MenuNode> ModMatrixTargetMenu::build(const ModulationUiState& state,
                                                 const std::function<bool(int slot)>& isSlotOccupied)
{
    auto& router = state.getRouter();

    std::set<int> controlled;

    for (const auto target : state.getControlledTargets())
        controlled.insert((int) target);

    std::vector<MenuNode> folders;

    for (const auto target : router.getBoundTargets())
    {
        if (ModulationTargets::isAmountTarget(target) || ModulationTargets::isDepthTarget(target))
            continue;

        const int slot = effectSlotOf(target);
        const bool reachable = controlled.count((int) target) > 0 || (slot >= 0 && isSlotOccupied && isSlotOccupied(slot));

        if (! reachable || router.findStrip(target) >= 0)
            continue;

        const auto section = sectionOf(target);

        auto folder = std::find_if(folders.begin(), folders.end(),
                                   [&section](const MenuNode& node) { return node.label == section; });

        if (folder == folders.end())
        {
            folders.push_back({ section, section, {} });
            folder = folders.end() - 1;
        }

        folder->children.push_back({ state.targetLabel(target), juce::String((int) target), {} });
    }

    return folders;
}
