/*
  ==============================================================================

    MatrixCellComponent.h
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <functional>
#include <memory>

#include "Core/Parameters/ApvtsEditableParameter.h"
#include "Core/Parameters/DomainStateEditableParameter.h"
#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Core/Parameters/ParameterRegistry.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Components/Interactive/MenuListComponent.h"
#include "Graphics/Components/Interactive/TextLabelDraggableComponent.h"
#include "Graphics/Components/InteractiveSlider/KnobComponent.h"
#include "Mix/UI/MixMatrixConfig.h"
#include "Modulation/ModulationUiState.h"

//==============================================================================
/** One grid cell: a modulation cell's amount and mode, or an output cell's level, unison count and detune. Message thread. */
class MatrixCellComponent final : public BaseComponent
{
public:
    enum class Kind { Modulation, Output };

    /** `source` is the row, and `destination` a slot or channel by `kind`; every reference must outlive this. */
    MatrixCellComponent(const MixMatrixConfig& config, Kind kind, int source, int destination,
                        ParameterRegistry& registry, DomainStateRegistry& domainState, DomainStateWatcher& watcher,
                        ModulationUiState* modulation);

    /** Removes the watch and drops the value attachment. */
    ~MatrixCellComponent() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    /** Opens the mode menu or the unison popup, for the keyboard's inward move. */
    void openSecondary();

    /** The mode or count box, in screen space, so the press that opened a popup from it can toggle it shut. */
    [[nodiscard]] juce::Rectangle<int> getSecondaryScreenBounds() const;

    /** The normalised value a double-click on the amount writes. */
    [[nodiscard]] float getResetDefault() const;

    /** Called to open the unison popup, since the grid owns it. */
    std::function<void()> onOpenUnison;

private:
    /** Puts the cell's mode on its mode box. */
    void refreshMode();

    /** Puts the cell's unison count on its count box. */
    void refreshCount();

    const MixMatrixConfig& config;
    Kind kind;
    int cell = 0;

    DomainStateRegistry& domainState;
    DomainStateWatcher& watcher;
    DomainStateRegistry::Handle modeHandle, unisonHandle;

    std::unique_ptr<ApvtsEditableParameter> editable;
    std::unique_ptr<TextLabelDraggableComponent> amount;
    std::unique_ptr<ButtonTextComponent> secondary;
    std::unique_ptr<MenuListComponent> modeMenu;

    // Output cells only, the editable declared first so it outlives the knob bound to it.
    std::unique_ptr<DomainStateEditableParameter> detuneEditable;
    std::unique_ptr<KnobComponent> detuneKnob;

    std::unique_ptr<juce::ParameterAttachment> attachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MatrixCellComponent)
};
