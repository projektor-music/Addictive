/*
  ==============================================================================

    HarmonicGlobalsComponent.h
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/ParameterRegistry.h"

#include "Generate/Overtone/Units/HarmonicGlobalsConfig.h"

#include "Graphics/Components/General/PanelComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Interactive/TextLabelDraggableComponent.h"
#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================
/**
    The harmonic chain's locked slot: the three controls that apply to every harmonic at once --
    phase, phase randomization, and how many harmonics survive the chain.

    It is the leftmost of the strip's six slots and therefore the LAST stage in signal order, which
    is not the obvious arrangement and is deliberate. Two of the controls it was designed around are
    per-note rather than shared, so they are unavoidably applied after everything the inserts do;
    drawn first, the picture would claim a phase remap could reshape already-randomized phases,
    which it cannot. The accepted cost is that harmonic count truncates after the inserts, so a
    curve drawn over the harmonic axis spans the full axis even when few partials survive.

    Locked means exactly that: it carries a header with its name and NO close or pop-out button,
    because there is nothing to remove and nothing on its face needs more room than the face gives.
    Every other slot in the strip has both.

    It owns no state. All three values are APVTS parameters and each field is bound straight to one,
    so the slot never has to be told a parameter changed and reflects a preset load or a host
    automation lane without any refresh path of its own. That is the difference between this and the
    output module, whose two toggles are domain state and therefore have to be polled.

    **Three controls, not four.** A progressive per-note phase offset was cut from the design
    deliberately, to see whether the face gets cluttered before anything is added to it -- three
    columns are materially less cramped than four in the same width. Do not add a fourth without
    asking.

    Fixed on neither axis, and that is a contract the strip depends on: a slot's size is derived by
    the strip dividing what is left of the bar after its gutters, so a slot declaring its own width
    would put two owners on one number.

    `registry` is held by reference and must outlive this component.
*/
class HarmonicGlobalsComponent  : public PanelComponent
{
public:
    /**
        Resolves `key`'s config, passes its panel key up to the base class, and builds the three
        columns, binding each field to its parameter.

        Takes one key, not two: the PanelConfig the base class needs is reached through
        HarmonicGlobalsConfig::getPanelKey() rather than being a second constructor argument, the
        same way OutputSectionComponent and OvertoneComponent do it.

        Every parameter lookup is dereferenced immediately, so all three must already be registered
        -- an unregistered ID is a build-time mistake that fails here rather than a slot drawn wired
        to nothing. Throws if `key` was never registered.
    */
    HarmonicGlobalsComponent(ConfigKeys::HarmonicGlobalsType key, ParameterRegistry& registryReference);

    void resized() override;

    /**
        The slot's own padding, overriding the PanelConfig's.

        PanelComponent answers this from the panel config every panel shares, which is where a
        *panel's* padding belongs -- the gap below a header strip. This slot's padding is its own
        layout number and lives in HarmonicGlobalsConfig beside its row heights, so the override is
        what makes getContentBounds() the band the columns are actually laid out in.
    */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override
    {
        return config.getPaddingKey();
    }

private:
    /**
        Column `index` of three, taken out of `content` with the gap removed from its inner edges.

        Edges are derived from the content width rather than by removing a fixed column width three
        times: integer division would otherwise strand a pixel at the right, making the last column
        narrower than the first by one. Taking the gap from the inside is what keeps the three
        columns tiling `content` exactly, so the slot's outer inset stays its padding alone.

        @param content The band all three columns are laid out within.
        @param index   0, 1 or 2, left to right.
    */
    [[nodiscard]] juce::Rectangle<int> columnAt(juce::Rectangle<int> content, int index) const;

    /** Places one label-over-value pair inside `column`, as a vertically centred group. */
    void layoutColumn(juce::Rectangle<int> column, TextLabelStaticComponent& label,
                      TextLabelDraggableComponent& field);

    const HarmonicGlobalsConfig& config;

    /** Held so the reference outlives the three fields built from it. Unread after construction. */
    ParameterRegistry& registry;

    std::unique_ptr<TextLabelStaticComponent> phaseLabel;
    std::unique_ptr<TextLabelStaticComponent> randomizeLabel;
    std::unique_ptr<TextLabelStaticComponent> countLabel;

    // One key styles all three; only the parameter each is bound to differs, which is content.
    std::unique_ptr<TextLabelDraggableComponent> phaseField;
    std::unique_ptr<TextLabelDraggableComponent> randomizeField;
    std::unique_ptr<TextLabelDraggableComponent> countField;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HarmonicGlobalsComponent)
};
