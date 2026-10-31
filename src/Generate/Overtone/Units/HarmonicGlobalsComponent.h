/*
  ==============================================================================

    HarmonicGlobalsComponent.h
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/ApvtsEditableParameter.h"
#include "Core/Parameters/ParameterRegistry.h"

#include "Generate/Overtone/Units/HarmonicGlobalsConfig.h"

#include "Graphics/Components/General/PanelComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Interactive/TextLabelDraggableComponent.h"

#include "Modulation/ModulationUiState.h"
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

    Locked means exactly that: there is nothing to remove and nothing on its face needs more room
    than the face gives, so it has no remove button and no way into an expanded editor. Every
    other slot in the strip has both.

    **It has no header either, as of 2026-09-06**, reversing this doc's own earlier statement that
    one was deliberate. The header carried a name and nothing else, and removing it does two things:
    it frees an 18px band, and it lets the slot read as part of the tuning column above rather than
    as a sixth box in a row of six. The name is NOT relocated -- the three column labels already say
    what the slot does, and the freed band is wanted for the generator's exit arrow, so putting a
    title back into it would spend exactly the space that removing the header existed to free.

    It owns no state. All three values are APVTS parameters and each field is bound straight to one,
    so the slot never has to be told a parameter changed and reflects a preset load or a host
    automation lane without any refresh path of its own. That is the difference between this and the
    output module, whose two toggles are domain state and therefore have to be polled.

    **Three controls, not four.** A progressive per-note phase offset was cut from the design
    deliberately, to see whether the face gets cluttered before anything is added to it -- three
    columns are materially less cramped than four in the same width. Do not add a fourth without
    asking.

    **Fixed WIDTH, free height**, which reverses the other half of the same earlier contract. The
    width is the tuning column's, because this slot sits directly beneath it and has to line up; that
    is a job the strip's division cannot do, so the number lives on this slot's own panel config and
    the strip reads it back through getFixedWidth(). The height is still the strip's to decide -- the
    bar is one row and every slot fills it.

    **The face carries no inset of its own, and reserves nothing.** It fills the square the strip
    deposits it in: its outline sits ON that square's edges, the way the tuning column's units sit on
    their panel's, rather than 2px inside them -- two boxes meant to read as one column cannot be
    inset differently. Its visible TOP edge is not its own at all; the strip positions it one row
    above its own bounds so that outline row is clipped away, leaving the divider line the top row's
    panels already draw as the slot's top edge.

    It reserved an 18px band across its top between 2026-09-06 and 2026-09-07, for the generator's
    exit arrow to run through. That went with the arrow, which now stays above the divider entirely:
    a reservation whose recorded reason is no longer true is worse than none, and removing it is also
    what re-centres the three columns -- with the band they sat 9px below centre.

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
    HarmonicGlobalsComponent(ConfigKeys::HarmonicGlobalsType key, ParameterRegistry& registryReference,
                             ModulationUiState* modulation = nullptr, int generator = 0);

    void resized() override;

    /**
        The slot's own padding, overriding the PanelConfig's. Currently none.

        PanelComponent answers this from the panel config every panel shares, which is where a
        *panel's* padding belongs -- the gap below a header strip. This slot's padding is its own
        layout number and lives in HarmonicGlobalsConfig beside its row heights, so the override is
        what makes getContentBounds() the band the columns are actually laid out in.

        The shipping slot declares no padding key at all, so this answers std::nullopt and the
        content band is the border box. The override stays rather than being deleted with the key:
        without it the slot would silently inherit the shared panel padding, which is a different
        number owned by a different config.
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

    // Declared before the fields they bind, so each adapter outlives the widget listening to it --
    // members are destroyed in reverse declaration order.
    std::unique_ptr<ApvtsEditableParameter> phaseEditable;
    std::unique_ptr<ApvtsEditableParameter> randomizeEditable;
    std::unique_ptr<ApvtsEditableParameter> countEditable;

    // One key styles all three; only the parameter each is bound to differs, which is content.
    std::unique_ptr<TextLabelDraggableComponent> phaseField;
    std::unique_ptr<TextLabelDraggableComponent> randomizeField;
    std::unique_ptr<TextLabelDraggableComponent> countField;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HarmonicGlobalsComponent)
};
