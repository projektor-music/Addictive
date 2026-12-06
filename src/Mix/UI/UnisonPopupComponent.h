/*
  ==============================================================================

    UnisonPopupComponent.h
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <array>
#include <functional>
#include <memory>

#include "Core/Parameters/DomainStateEditableParameter.h"
#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Graphics/Components/General/PanelComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Components/Interactive/MenuListComponent.h"
#include "Graphics/Components/Interactive/TextLabelDraggableComponent.h"
#include "Mix/UI/MixMatrixConfig.h"

//==============================================================================
/** An output cell's unison count, detune, range, spacing, blend, spread and style. Message thread. */
class UnisonPopupComponent final : public PanelComponent
{
public:
    /** `cell` is slot * 8 + channel; every reference must outlive this. */
    UnisonPopupComponent(const MixMatrixConfig& config, int cell, DomainStateRegistry& domainState, DomainStateWatcher& watcher);

    ~UnisonPopupComponent() override;

    void resized() override;

    /** Closes on Escape. */
    bool keyPressed(const juce::KeyPress& key) override;

    /** Whether `screenPoint` lands on this popup or on the menu one of its rows opened. */
    [[nodiscard]] bool containsScreenPoint(juce::Point<int> screenPoint) const;

    /** Called when the keyboard dismisses the popup. */
    std::function<void()> onDismiss;

private:
    static constexpr int valueCount = 5, choiceCount = 2, rowCount = valueCount + choiceCount;

    /** Shows each choice row's current option. */
    void refreshChoices();

    /** Opens choice row `choice`'s menu, or closes it when that row's menu is already open. */
    void openChoice(size_t choice);

    const MixMatrixConfig& config;
    DomainStateRegistry& domainState;
    DomainStateWatcher& watcher;
    const int cell;

    std::array<std::unique_ptr<DomainStateEditableParameter>, valueCount> editables;
    std::array<std::unique_ptr<TextLabelDraggableComponent>, valueCount> values;

    std::array<DomainStateRegistry::Handle, choiceCount> choiceHandles {};
    std::array<std::unique_ptr<ButtonTextComponent>, choiceCount> choices;
    std::unique_ptr<MenuListComponent> choiceMenu;
    size_t openedChoice = 0;

    // In display order, so one loop lays every row out whatever its control.
    std::array<std::unique_ptr<TextLabelStaticComponent>, rowCount> labels;
    std::array<juce::Component*, rowCount> controls {};
};
