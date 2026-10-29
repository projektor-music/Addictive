/*
  ==============================================================================

    ModMatrixStripComponent.h
    Created: 24 Oct 2026 6:19:13pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <functional>
#include <memory>
#include <vector>

#include "Core/Parameters/DomainStateEditableParameter.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Interactive/ButtonIconComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Components/Interactive/MenuDropdownComponent.h"
#include "Graphics/Components/Interactive/MenuNode.h"
#include "Graphics/Components/Interactive/TextLabelDraggableComponent.h"
#include "Graphics/Components/Viewport/ViewportVerticalComponent.h"
#include "Graphics/Units/ConfirmPopupComponent.h"
#include "Modulation/Matrix/ModMatrixAnalyzerComponent.h"
#include "Modulation/Matrix/ModMatrixBlockComponent.h"
#include "Modulation/Matrix/ModMatrixConfig.h"
#include "Modulation/Matrix/ModTargetPath.h"
#include "Modulation/ModulationRouter.h"
#include "Modulation/ModulationUiState.h"

//==============================================================================
/**
    One modulated target's card: its name on top, its modulator blocks and the add-modulator card in a scrolling
    list, and a bottom stage holding the meter, the amount, bypass and delete.

    Threading: message thread only.

    Ownership & lifetime: owned by ModMatrixComponent and rebuilt whenever the card order changes, so it holds
    its strip element and assignment indices only for its own short life. Holds the config and the state by
    reference; both outlive it. Unwatches in its destructor.
*/
class ModMatrixStripComponent final : public BaseComponent,
                                      public juce::DragAndDropTarget
{
public:
    /**
        Builds the card for `strip`, a navigation level titled with its target's name.

        @param cables the patch's live cables, which name a cable target's card; read only here.
    */
    ModMatrixStripComponent(const ModMatrixConfig& config, ModulationUiState& state,
                            const ModulationRouter::OrderedStrip& strip, const std::vector<LiveCable>& cables);

    /** Drops this card's watch, which the watcher holds as a bare owner pointer. */
    ~ModMatrixStripComponent() override;

    /** Which value this card belongs to. */
    [[nodiscard]] ModTarget getTarget() const noexcept { return target; }

    /** Called with every wheel event the card's list does not use, so the tab can scroll its row. */
    std::function<void(const juce::MouseEvent&, const juce::MouseWheelDetails&)> onRowWheel;

    /** Hands `wheel` to onRowWheel. */
    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;

    /** The modulators holding fewer than ModulationTargets::maxAssignmentsPerPair assignments on this card, as menu nodes whose ids are source numbers. */
    [[nodiscard]] std::vector<MenuNode> addableModulators() const;

    /** The normalised range `assignmentIndex`'s assignment moves the target over, at the card's current amount. */
    [[nodiscard]] juce::Range<float> rangeOf(int assignmentIndex) const;

    /** Fills and outlines the card, then draws the divider above the bottom stage. */
    void paint(juce::Graphics& g) override;

    /** Lays the name, the list, the divider and the bottom stage out, top to bottom. */
    void resized() override;

    /** Whether `details` is a chip drag, the only drag a card takes. */
    bool isInterestedInDragSource(const SourceDetails& details) override;

    /** Adds the dropped modulator to this card's target. */
    void itemDropped(const SourceDetails& details) override;

    /** Enter while a modulator is armed adds it to this card's target; otherwise it does nothing and returns false. */
    bool activate() override;

private:
    /** Adds `source` onto this card's target at 0 depth, unipolar, unless it is already there. */
    void addModulator(ModulationSourceId source);

    /** Re-reads the bypass into its toggle and the card's opacity. What the watch fires. */
    void reloadFromState();

    /** Deletes the card at once when it has no modulators, else raises a confirmation first. */
    void beginDelete();

    const ModMatrixConfig& config;
    ModulationUiState& state;
    ModTarget target;

    // The card name on one line, for the title and the delete confirmation.
    juce::String flatName;

    std::unique_ptr<TextLabelStaticComponent> nameLabel;

    std::unique_ptr<ViewportVerticalComponent> body;
    std::unique_ptr<juce::Component> blockList;
    std::vector<std::unique_ptr<ModMatrixBlockComponent>> blocks;
    std::unique_ptr<MenuDropdownComponent> addModulatorMenu;

    std::unique_ptr<ModMatrixAnalyzerComponent> analyzer;
    std::unique_ptr<TextLabelStaticComponent> amountLabel;

    // Declared before the field that borrows it; null when the target has no strip element.
    std::unique_ptr<DomainStateEditableParameter> amountEditable;
    std::unique_ptr<TextLabelDraggableComponent> amountField;

    std::unique_ptr<ButtonTextComponent> bypassToggle;
    std::unique_ptr<ButtonIconComponent> deleteButton;

    // Kept until the next raise or this card's destruction, because its own button's click is on the stack when it is answered.
    std::unique_ptr<ConfirmPopupComponent> deleteConfirm;

    // Where resized() put the divider, so paint() draws it in the same place.
    juce::Rectangle<int> dividerBounds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModMatrixStripComponent)
};
