/*
  ==============================================================================

    MenuStepperComponent.h
    Created: 17 Oct 2026 6:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/Interactive/ButtonIconComponent.h"
#include "Graphics/Components/Interactive/MenuDropdownComponent.h"
#include "Graphics/Components/Interactive/MenuNode.h"
#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Units/MenuStepperConfig.h"

#include <functional>
#include <memory>
#include <optional>
#include <vector>

//==============================================================================
/** A dropdown between a back arrow on its left and a forward arrow on its right, stepping through the dropdown's leaves in order and wrapping at both ends. Message thread. */
class MenuStepperComponent final : public BaseComponent
{
public:
    /** Builds both arrows and the dropdown from `key`'s config, showing `nodes` with `selectedId` chosen. */
    MenuStepperComponent(ConfigKeys::MenuStepperType key, std::vector<MenuNode> nodes, const juce::String& selectedId = {});

    /** Fired with the new leaf's id when the dropdown picks one or an arrow steps. */
    std::function<void(const juce::String& id)> onSelect;

    /** Replaces the dropdown's entries. */
    void setNodes(std::vector<MenuNode> nodes);

    /** Shows `id` as chosen without firing onSelect. */
    void setSelectedId(const juce::String& id);

    /** The chosen leaf's id, or empty when none is chosen. */
    [[nodiscard]] juce::String getSelectedId() const;

    /** Steps one leaf back (-1) or forward (+1), wrapping, and fires onSelect. */
    void step(int direction);

    /** The leaf id `direction` steps from `currentId` reach in `nodes`, depth first, wrapping; the first or last leaf when `currentId` is not a leaf; empty when there are no leaves. */
    [[nodiscard]] static juce::String steppedId(const std::vector<MenuNode>& nodes, const juce::String& currentId, int direction);

    void resized() override;

    [[nodiscard]] std::optional<int> getFixedWidth() const override { return config.getFixedWidth(); }
    [[nodiscard]] std::optional<int> getFixedHeight() const override { return config.getFixedHeight(); }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey() const override { return config.getMarginKey(); }

private:
    const MenuStepperConfig& config;
    std::vector<MenuNode> nodes;
    std::unique_ptr<ButtonIconComponent> backButton, forwardButton;
    std::unique_ptr<MenuDropdownComponent> dropdown;
};
