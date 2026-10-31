/*
  ==============================================================================

    TuningComponent.h
    Created: 25 Jun 2026 10:02:58pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Managers/ColorManager.h"

#include "Core/Parameters/ApvtsEditableParameter.h"
#include "Core/Parameters/ParameterRegistry.h"
#include "Core/Parameters/ParameterConfigs.h"

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/Interactive/TextLabelDraggableComponent.h"

#include "Modulation/ModulationUiState.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Units/TuningConfig.h"

//==============================================================================
/**
    The pitch-editing panel: five drag-to-edit numeric fields with their descriptors.

    Octave, semitone and cent sit in a three-row left column; coarse pitch and frequency offset in
    a four-row right column. Each field is bound straight to its parameter, so this class holds no
    value state of its own and never needs to be told a parameter changed.

    Fixed on both axes -- it forwards its config's sizes, so it is an opaque, non-flexing member of
    whatever row lays it out. Its authored size is what its interior geometry is proportioned
    against.
*/
class TuningComponent  : public BaseComponent
{
public:
    /**
        Resolves `key`'s config and builds all ten children, binding five of them to parameters.

        Every tuning parameter must already be registered: the constructor dereferences the
        parameter lookup for each one, so an unregistered ID is a null dereference rather than a
        recoverable error.

        `registry` and the config are both held by reference and must outlive this component.
        Throws if `key` was never registered. Adopts its fixed size before returning, so the
        component already claims its space before any layout pass.
    */
    TuningComponent(ConfigKeys::TuningType key, ParameterRegistry& registry,
                    ModulationUiState* modulation = nullptr, int generator = 0);

    void paint (juce::Graphics&) override;
    void resized() override;

    /** Forwards the config's own per-axis optional verbatim. */
    [[nodiscard]] std::optional<int> getFixedWidth() const override { return config.getFixedWidth(); }

    /** Forwards the config's own per-axis optional verbatim. */
    [[nodiscard]] std::optional<int> getFixedHeight() const override { return config.getFixedHeight(); }

    /** Forwards the config's padding key, so both columns are laid out inside the unit's border. */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

    /**
        The width of the descriptor column for a pitch unit `contentWidth` pixels wide.

        Public and static because the scale unit stacked above this one has to land on the same
        split -- the two are drawn as one column, and an 8px disagreement between them reads as a
        misalignment rather than as two units. Extracting it is what makes them provably identical
        at every width instead of identical at the 200 they happen to share.

        The direction of the dependency is deliberate: the scale unit reads this, not the other way
        round. This unit's split is the constrained one -- its value field has to fit "-100 ct" and
        its descriptor has to fit "Semitone", where the scale unit's descriptors are short words
        with room to spare.

        Pure, so it can be swept across every width the units might be given rather than sampled at
        the one width they happen to share today. Never negative, and never wider than
        `contentWidth`.

        @param contentWidth The unit's content band width -- its bounds minus its padding, not its
                            bounds.
    */
    [[nodiscard]] static int labelBandWidth(int contentWidth) noexcept;

private:
    /**
        How this unit divides horizontally, and the gap between the halves.

        Class constants rather than function-local ones as of 2026-09-11, because labelBandWidth()
        has to reach them and a second unit now depends on the answer. They stay OUT of config: a
        ratio says how this unit DIVIDES, which is structure, where the box model owns how far
        things sit apart.

        middleGap is separation ON TOP of ordinary widget spacing -- the columns' innermost children
        each contribute a margin as well, so the visible separation is middleGap plus those two
        margins.

        descriptorRatio is an even split, where the descriptor used to take the wider share. That
        was authored when the field held only digits; it prints its parameter unit alongside them
        as of 2026-08-24, and "-100 ct" did not fit -- drawText clips with an ellipsis rather than
        shrinking, so the cent field simply lost its unit. "Semitone" is the longest descriptor and
        still clears its narrower box; TuningComponent_WidestValues is the baseline that holds both
        halves of that.
    */
    static constexpr float middleRatio     = 0.6f;
    static constexpr int   middleGap       = 10;
    static constexpr float descriptorRatio = 0.5f;

    /**
        The width of the left column for a unit `contentWidth` pixels wide.

        Split out so resized() and labelBandWidth() share it rather than each applying the ratio:
        the band is a fraction OF this column, so a second copy of the column arithmetic would put
        the two units back on numbers that merely ought to agree.

        @param contentWidth The unit's content band width, as labelBandWidth() takes it.
    */
    [[nodiscard]] static int leftColumnWidth(int contentWidth) noexcept;

    const TuningConfig& config;
    ParameterRegistry& registry;

    // Declared before the fields they bind, so each adapter outlives the widget listening to it --
    // members are destroyed in reverse declaration order.
    std::unique_ptr<ApvtsEditableParameter> octaveEditable;
    std::unique_ptr<ApvtsEditableParameter> semitoneEditable;
    std::unique_ptr<ApvtsEditableParameter> centEditable;
    std::unique_ptr<ApvtsEditableParameter> coarsePitchEditable;
    std::unique_ptr<ApvtsEditableParameter> frequencyOffsetEditable;

    std::unique_ptr<TextLabelDraggableComponent> octave;
    std::unique_ptr<TextLabelDraggableComponent> semitone;
    std::unique_ptr<TextLabelDraggableComponent> cent;
    std::unique_ptr<TextLabelDraggableComponent> coarsePitch;
    std::unique_ptr<TextLabelDraggableComponent> frequencyOffset;

    std::unique_ptr<TextLabelStaticComponent> octaveLabel;
    std::unique_ptr<TextLabelStaticComponent> semitoneLabel;
    std::unique_ptr<TextLabelStaticComponent> centLabel;
    std::unique_ptr<TextLabelStaticComponent> coarsePitchLabel;
    std::unique_ptr<TextLabelStaticComponent> frequencyOffsetLabel;

    /**
        Positions the left column's three rows -- octave, semitone, cent -- filling `bounds`.

        Each row holds its descriptor beside its field. The children tile `bounds` exactly: every
        gap between them is two adjacent margins meeting, so this sets no spacing of its own.

        @param bounds          The left column's area, already inside this unit's padding.
        @param descriptorWidth How much of each row the descriptor takes, handed in rather than
                               recomputed so the caller's labelBandWidth() is the only place the
                               split is decided.
    */
    void layoutLeftColumn(juce::Rectangle<int> bounds, int descriptorWidth);

    /**
        Positions the right column's two descriptor/field pairs -- coarse pitch and frequency
        offset -- filling `bounds`.

        Descriptors here are stacked ABOVE their fields rather than beside them, which is why this
        column fits four elements where the left one fits three. Tiles `bounds` exactly, as its
        sibling does.

        @param bounds The right column's area, already inside this unit's padding.
    */
    void layoutRightColumn(juce::Rectangle<int> bounds);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TuningComponent)
};
