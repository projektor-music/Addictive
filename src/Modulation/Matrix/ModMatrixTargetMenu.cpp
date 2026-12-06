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

namespace
{
    /** Whether `target` is one of an effect instance's cable gains, mutes or solos, which only a live cable lists. */
    bool isCableTarget(const ModTarget target)
    {
        const int slot = ModTargetPath::effectSlotOf(target);

        return slot >= 0 && (int) target - ModulationTargets::effectInstanceBase(slot) >= ModulationTargets::effectCableGainOffset;
    }

    /** The child of `folder` labelled `label`, created at the end when it does not exist yet. */
    MenuNode& childFolder(MenuNode& folder, const juce::String& label)
    {
        auto found = std::find_if(folder.children.begin(), folder.children.end(),
                                  [&label](const MenuNode& node) { return node.label == label && ! node.children.empty(); });

        if (found != folder.children.end())
            return *found;

        folder.children.push_back({ label, label, {} });
        return folder.children.back();
    }
}

std::vector<MenuNode> ModMatrixTargetMenu::build(const ModulationUiState& state,
                                                 const std::function<bool(int slot)>& isSlotOccupied,
                                                 const std::vector<LiveCable>& cables,
                                                 const std::function<bool(int generator)>& isGeneratorHeld)
{
    auto& router = state.getRouter();

    std::set<int> controlled;

    for (const auto target : state.getControlledTargets())
        controlled.insert((int) target);

    std::vector<MenuNode> top;

    for (const auto& name : ModTargetPath::topFolders())
        top.push_back({ name, name, {} });

    const auto insert = [&](const ModTarget target)
    {
        if (router.findStrip(target) >= 0)
            return;

        const auto levels = ModTargetPath::of(target, state, cables);
        const int topIndex = ModTargetPath::topFolders().indexOf(levels.front().text);

        if (topIndex < 0 || levels.size() < 2)
            return;

        // A folder only exists once a leaf lands in it, so an empty folder never shows.
        MenuNode* folder = &top[(size_t) topIndex];

        for (size_t level = 1; level + 1 < levels.size(); ++level)
            folder = &childFolder(*folder, levels[level].text);

        folder->children.push_back({ levels.back().text, juce::String((int) target), {} });
    };

    for (const auto target : router.getBoundTargets())
    {
        if (ModulationTargets::isAmountTarget(target) || ModulationTargets::isDepthTarget(target) || isCableTarget(target))
            continue;

        // A hidden generator's controls are built and wired all the same, so they say nothing here.
        if (const int generator = ModulationTargets::generatorOf(target);
            generator >= 0 && isGeneratorHeld && ! isGeneratorHeld(generator))
            continue;

        const int slot = ModTargetPath::effectSlotOf(target);

        if (controlled.count((int) target) > 0 || (slot >= 0 && isSlotOccupied && isSlotOccupied(slot)))
            insert(target);
    }

    for (const auto& cable : cables)
        for (const auto target : { cable.sourceGain, cable.destinationGain, cable.mute, cable.solo })
            insert(target);

    // An amount or depth of an amount or depth is not a target, so only a real card contributes.
    for (const auto& card : router.orderedStrips({}))
    {
        if (ModulationTargets::isAmountTarget(card.target) || ModulationTargets::isDepthTarget(card.target))
            continue;

        const auto amount = ModulationTargets::amountTargetFor(card.target);

        if (router.targetName(amount).isNotEmpty())
            insert(amount);

        for (const int index : card.assignmentIndices)
        {
            const auto depth = ModulationTargets::depthTargetFor(router.getAssignment(index).source, card.target,
                                                                 router.occurrenceOf(index));

            if (router.targetName(depth).isNotEmpty())
                insert(depth);
        }
    }

    // Nothing to open, so the folder itself is dimmed rather than holding a placeholder row.
    for (auto& folder : top)
        if (folder.children.empty())
        {
            folder.id = {};
            folder.enabled = false;
        }

    return top;
}
