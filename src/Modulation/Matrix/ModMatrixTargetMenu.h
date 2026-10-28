/*
  ==============================================================================

    ModMatrixTargetMenu.h
    Created: 28 Oct 2026 9:01:41pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <functional>
#include <vector>

#include "Graphics/Components/Interactive/MenuNode.h"
#include "Modulation/ModulationTargets.h"
#include "Modulation/ModulationUiState.h"

//==============================================================================

/** Builds the Mod Matrix's add-parameter menu. */
class ModMatrixTargetMenu final
{
public:
    /** Nothing to construct: this type is a named scope for shared functions, not an object. */
    ModMatrixTargetMenu() = delete;

    /**
        One folder per section, one leaf per real target that has a live control or belongs to a slot
        `isSlotOccupied` accepts, and has no card yet; a leaf's id is its target number.
    */
    [[nodiscard]] static std::vector<MenuNode> build(const ModulationUiState& state,
                                                     const std::function<bool(int slot)>& isSlotOccupied);

    /** The folder `target` is listed under: "Overtone Generator", "Amp Envelope", "LFO 1", "Insert <n>" or the effect's instance name. */
    [[nodiscard]] static juce::String sectionOf(ModTarget target);

private:
    /** The effect slot whose numbers hold `target`, or -1 for a target outside the effect family. */
    [[nodiscard]] static int effectSlotOf(ModTarget target);
};
