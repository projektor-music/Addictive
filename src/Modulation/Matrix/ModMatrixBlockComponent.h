/*
  ==============================================================================

    ModMatrixBlockComponent.h
    Created: 24 Oct 2026 6:30:05pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <functional>
#include <memory>
#include <optional>

#include "Core/Parameters/DomainStateEditableParameter.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Interactive/ButtonIconComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Components/Interactive/TextLabelDraggableComponent.h"
#include "Modulation/Matrix/ModMatrixConfig.h"
#include "Modulation/ModulationTargets.h"
#include "Modulation/ModulationUiState.h"

//==============================================================================
/**
    One assignment inside a Mod Matrix card: its modulator's name and remove on top, its depth and polarity beneath,
    inside an outline in the modulator's accent.

    Addresses its assignment by (source, target, occurrence) for every write, and by the index it was built with only for the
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

    /** Called with true when the pointer enters this block or any child, false when it leaves all of them. */
    std::function<void(bool)> onHoverChanged;

    /** Fills the block with a tint of its modulator's accent and outlines it in the accent. */
    void paint(juce::Graphics& g) override;

    /** Lays the name and remove on the first row and the depth and polarity on the second. */
    void resized() override;

    /** Focuses this block's modulator on its name, and switches the depth's reading anywhere else on the block's own background. */
    void mouseDown(const juce::MouseEvent& event) override;

    /** Reports a hover change through onHoverChanged; the block listens to its children as well. */
    void mouseEnter(const juce::MouseEvent& event) override;

    /** Reports a hover change through onHoverChanged. */
    void mouseExit(const juce::MouseEvent& event) override;

    /** The config's block padding, which insets the controls from the outline. */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getBlockPaddingKey(); }

private:
    /** Re-reads the polarity into its toggle and repaints. What the watch fires. */
    void reloadFromState();

    /** Fires onHoverChanged when the pointer's being over this block or a child has changed. */
    void updateHover();

    /** What the depth field prints, as a percentage or in the target's own units. */
    [[nodiscard]] juce::String depthText(float depth) const;

    const ModMatrixConfig& config;
    ModulationUiState& state;

    ModulationSourceId source;
    ModTarget target;
    const int occurrence;

    // Declared before the field that borrows it.
    std::unique_ptr<DomainStateEditableParameter> depthEditable;

    std::unique_ptr<TextLabelStaticComponent> sourceName;
    std::unique_ptr<TextLabelDraggableComponent> depthField;
    std::unique_ptr<ButtonTextComponent> bipolarToggle;
    std::unique_ptr<ButtonIconComponent> removeButton;

    // Per block, so two modulators on one parameter can be read one in percent and one in semitones.
    bool showNativeDepth = false;

    // What onHoverChanged last reported, so an enter or exit between two children reports nothing.
    bool hovered = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModMatrixBlockComponent)
};
