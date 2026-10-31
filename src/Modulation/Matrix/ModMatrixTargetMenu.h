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
#include "Modulation/Matrix/ModTargetPath.h"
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
        Five top folders in ModTargetPath::topFolders() order, nested by each reachable target's path, leaves' ids being target numbers.

        Reachable: a real target with a live control or in a slot `isSlotOccupied` accepts, a cable target of a cable in `cables`, and the amount and every assignment's depth of each existing card; a target with a card is left out. An empty top folder holds one leaf with an empty id.
    */
    [[nodiscard]] static std::vector<MenuNode> build(const ModulationUiState& state,
                                                     const std::function<bool(int slot)>& isSlotOccupied,
                                                     const std::vector<LiveCable>& cables,
                                                     const std::function<bool(int generator)>& isGeneratorHeld = {});
};
