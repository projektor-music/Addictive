/*
  ==============================================================================

    InsertParamsEditorComponent.h
    Created: 1 Nov 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <array>
#include <memory>
#include <vector>

#include "Core/Parameters/DomainStateWatcher.h"
#include "Core/Parameters/ParameterRegistry.h"
#include "Generate/Overtone/Inserts/HarmonicChainState.h"
#include "Generate/Overtone/Inserts/InsertLibrary.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Interactive/TextLabelDraggableComponent.h"
#include "Graphics/Components/InteractiveSlider/KnobComponent.h"
#include "Graphics/Units/MenuStepperComponent.h"
#include "Modulation/ModulationUiState.h"

//==============================================================================
/** An insert's graph, option menus and one knob cell per parameter, in a floating window. Message thread. */
class InsertParamsEditorComponent final : public BaseComponent, private juce::Timer
{
public:
    /** Every reference must outlive this; `modulation` may be null. */
    InsertParamsEditorComponent(const InsertDescription& description, HarmonicChainState& chain, ParameterRegistry& registry,
                                DomainStateRegistry& domainState, DomainStateWatcher& watcher,
                                ModulationUiState* modulation, int block, int generator);

    /** Stops the graph timer and removes every watch. */
    ~InsertParamsEditorComponent() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    /** The Layout spec's size. */
    [[nodiscard]] juce::Rectangle<int> getPreferredBounds() const;

private:
    /** One knob, its name and its value field, all on one modulation target. */
    struct KnobCell
    {
        // First, so it outlives the two widgets bound to it; members are destroyed in reverse declaration order.
        std::unique_ptr<ApvtsEditableParameter> editable;

        std::unique_ptr<KnobComponent> knob;
        std::unique_ptr<TextLabelStaticComponent> name;
        std::unique_ptr<TextLabelDraggableComponent> value;
    };

    /** 30 Hz: repaints the graph when a value moved. */
    void timerCallback() override;

    /** Builds one cell over `editable` and wires it to `target`. */
    void addCell(std::unique_ptr<ApvtsEditableParameter> editable, const juce::String& name, ModTarget target);

    /** Rebuilds the option menus from what the chain stores, since lane 1's choices follow lane 0. */
    void rebuildMenus();

    /** Where the graph is drawn. */
    [[nodiscard]] juce::Rectangle<int> graphBounds() const;

    /** Whether this effect has any option menu. */
    [[nodiscard]] bool hasMenus() const;

    InsertDescription description;
    HarmonicChainState& chain;
    DomainStateRegistry& domainState;
    DomainStateWatcher& watcher;
    ModulationUiState* modulation;
    int block, generator;

    std::array<std::unique_ptr<MenuStepperComponent>, insertOptionCount> menus;
    std::array<int, insertOptionCount> shownOptions {};
    std::vector<KnobCell> cells;
    InsertParams paintedParams;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(InsertParamsEditorComponent)
};
