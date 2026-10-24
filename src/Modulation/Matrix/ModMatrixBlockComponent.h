/*
  ==============================================================================

    ModMatrixBlockComponent.h
    Created: 24 Oct 2026 6:30:05pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <memory>
#include <optional>

#include "Core/Parameters/DomainStateEditableParameter.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Interactive/ButtonIconComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Components/Interactive/TextLabelDraggableComponent.h"
#include "Graphics/Configs/Components/ModulationRowConfig.h"
#include "Modulation/Matrix/ModMatrixConfig.h"
#include "Modulation/ModulationTargets.h"
#include "Modulation/ModulationUiState.h"

//==============================================================================
/**
    One assignment inside a Mod Matrix strip: its modulator's name on top, and its depth, polarity and delete beneath.

    Addresses its assignment by (source, target) for every write, and by the index it was built with only for the
    depth adapter, which the tab replaces whenever that index moves.

    Threading: message thread only.

    Ownership & lifetime: owned by its strip; holds the configs and the state by reference, all of which outlive it,
    and unwatches in its destructor.
*/
class ModMatrixBlockComponent final : public BaseComponent
{
public:
    /** Builds the block for the assignment at `assignmentIndex`, from `source` onto `target`; a navigation level titled with the modulator's name. */
    ModMatrixBlockComponent(const ModMatrixConfig& config, ModulationUiState& state,
                            ModulationSourceId source, ModTarget target, int assignmentIndex);

    /** Drops this block's watch, which the watcher holds as a bare owner pointer. */
    ~ModMatrixBlockComponent() override;

    /** Which modulator this block edits. */
    [[nodiscard]] ModulationSourceId getSource() const noexcept { return source; }

    /** Draws the type-accent strip down the left edge. */
    void paint(juce::Graphics& g) override;

    /** Lays the name across the top half and the depth, polarity and delete across the bottom half. */
    void resized() override;

    /** Focuses this block's modulator on the accent strip, and switches the depth's reading anywhere else on the block's own background. */
    void mouseDown(const juce::MouseEvent& event) override;

    /** The popup row's padding key, which insets the controls from the block's edges. */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return rowConfig.getPaddingKey(); }

private:
    /** Re-reads the polarity into its toggle and repaints. What the watch fires. */
    void reloadFromState();

    /** The strip down the left edge, in this block's coordinates. */
    [[nodiscard]] juce::Rectangle<int> getAccentBounds() const;

    /** What the depth field prints, as a percentage or in the target's own units. */
    [[nodiscard]] juce::String depthText(float depth) const;

    const ModMatrixConfig& config;
    const ModulationRowConfig& rowConfig;
    ModulationUiState& state;

    ModulationSourceId source;
    ModTarget target;

    // Declared before the field that borrows it.
    std::unique_ptr<DomainStateEditableParameter> depthEditable;

    std::unique_ptr<TextLabelStaticComponent> sourceName;
    std::unique_ptr<TextLabelDraggableComponent> depthField;
    std::unique_ptr<ButtonTextComponent> bipolarToggle;
    std::unique_ptr<ButtonIconComponent> removeButton;

    // Per block, so two modulators on one parameter can be read one in percent and one in semitones.
    bool showNativeDepth = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModMatrixBlockComponent)
};
