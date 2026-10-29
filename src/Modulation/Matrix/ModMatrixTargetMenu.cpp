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

#include "Modulation/Matrix/ModTargetPath.h"

//==============================================================================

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

        const int slot = ModTargetPath::effectSlotOf(target);
        const bool reachable = controlled.count((int) target) > 0 || (slot >= 0 && isSlotOccupied && isSlotOccupied(slot));

        if (! reachable || router.findStrip(target) >= 0)
            continue;

        const auto section = ModTargetPath::of(target, state, {})[1].text;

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
