/*
  ==============================================================================

    AhdsrComponent.h
    Created: 23 Aug 2026 3:31:07pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <array>
#include <memory>
#include <optional>

#include "Core/Parameters/ApvtsEditableParameter.h"
#include "Core/Parameters/ParameterRegistry.h"

#include "Graphics/Components/General/PanelComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Interactive/TextLabelDraggableComponent.h"
#include "Graphics/Components/InteractiveSlider/KnobComponent.h"
#include "Graphics/Configs/ConfigKeys.h"

#include "Modulation/Ahdsr/AhdsrBinding.h"
#include "Modulation/Ahdsr/AhdsrConfig.h"
#include "Graphics/Components/Interactive/ScrollBarHorizontalComponent.h"

#include "Modulation/Ahdsr/AhdsrGraphComponent.h"

#include "Modulation/ModulationUiState.h"

//==============================================================================
/**
    One envelope's card, the binding naming which: the graph across the top, five stage columns beneath it.

    Each column is a knob, a name and a value readout, all three bound to the same parameter. The
    knob and the readout are two separate controls on one value deliberately -- the readout already
    owns number formatting, drag-to-adjust, double-click reset and parameter listening, so pairing
    reuses all of it rather than reimplementing formatting inside the knob, and it leaves two ways
    to set a value: drag the knob for feel, drag the number for precision. The cost, accepted, is
    two components per parameter that must agree on the same juce::RangedAudioParameter.

    **The anchor envelope's config draws in the modulator panel's own chrome colours, and that is a
    protection cue rather than a style choice.** That envelope is fixed in place -- it cannot be
    deleted or reordered the way a modulator card can -- so it has to read as part of the panel's
    frame rather than as one more card sitting inside it. Its panel and header share the modulation
    panel's colour roles outright instead of holding matching copies, so the cue cannot drift.

    Layout: the graph takes the config's share of the content height and the stage row takes the
    rest. Both splits go through BaseComponent::layoutRow(), which is the single point at which the
    editor-wide downscale step is applied -- a component laying itself out by hand would silently
    opt out of it.

    Call order: as PanelComponent requires, this class's resized() positions its own children first
    and chains to the base last, because the base's child-visibility pass reads the positions this
    one has just set.
*/
class AhdsrComponent  : public PanelComponent
{
public:
    /**
        Resolves `key`'s config and builds the graph and all five stage columns.

        Every child parameter `binding` names is looked up from `registry` and dereferenced
        immediately, so the envelope's eight parameters must already be registered -- in practice,
        construct the registry first. Neither is retained beyond construction. Throws if `key`, or
        any key it names, was never registered.
    */
    AhdsrComponent(ConfigKeys::AhdsrType key, const AhdsrBinding& binding, ParameterRegistry& registry,
                   ModulationUiState* modulation = nullptr);

    ~AhdsrComponent() override;

    void resized() override;

    /**
        This card's fixed size per axis, forwarded from its own config rather than from the panel's.

        Deliberately overrides PanelComponent's forwarding of the PanelConfig pair: the card's size
        is a property of the card, and reading it from two configs would let them disagree.
    */
    [[nodiscard]] std::optional<int> getFixedWidth()  const override { return config.getFixedWidth();  }
    [[nodiscard]] std::optional<int> getFixedHeight() const override { return config.getFixedHeight(); }

private:
    /** The five stages, in the left-to-right order their columns appear in. */
    enum Stage { Attack = 0, Hold, Decay, Sustain, Release, StageCount };

    /**
        One stage's column: a knob, the stage's name, and its value readout.

        A struct rather than five parallel arrays because the three are only ever built, laid out
        and destroyed together -- keeping them adjacent is what stops a future edit updating two of
        the three.
    */
    struct StageColumn
    {
        // First, so it outlives the readout listening to it -- members are destroyed in reverse
        // declaration order.
        std::unique_ptr<ApvtsEditableParameter> editable;

        std::unique_ptr<KnobComponent> knob;
        std::unique_ptr<TextLabelStaticComponent> name;
        std::unique_ptr<TextLabelDraggableComponent> value;
    };

    /**
        Pushes the graph's current view into the scrollbar.

        One-directional on purpose: the graph owns the view and the bar only draws it, so this is
        the only thing that ever writes to the bar. The bar's own drag goes the other way, straight
        into the graph, and does not come back through here -- which is what keeps the two from
        chasing each other.
    */
    void syncScrollBar();

    const AhdsrConfig& config;

    std::unique_ptr<AhdsrGraphComponent> graph;

    // The graph's time axis, made visible and draggable. It holds no view state of its own; the
    // graph stays the single source of truth for where the axis is.
    std::unique_ptr<ScrollBarHorizontalComponent> scrollBar;

    std::array<StageColumn, StageCount> columns;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AhdsrComponent)
};
