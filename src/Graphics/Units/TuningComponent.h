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

#include "Core/Parameters/ParameterRegistry.h"
#include "Core/Parameters/ParameterConfigs.h"

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/Interactive/TextLabelDraggableComponent.h"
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
    TuningComponent(ConfigKeys::TuningType key, ParameterRegistry& registry);

    ~TuningComponent() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    /** Forwards the config's own per-axis optional verbatim. */
    [[nodiscard]] std::optional<int> getFixedWidth() const override { return config.getFixedWidth(); }

    /** Forwards the config's own per-axis optional verbatim. */
    [[nodiscard]] std::optional<int> getFixedHeight() const override { return config.getFixedHeight(); }

    /** Forwards the config's padding key, so both columns are laid out inside the unit's border. */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

private:
    const TuningConfig& config;
    ParameterRegistry& registry;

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

        @param bounds The left column's area, already inside this unit's padding.
    */
    void layoutLeftColumn(juce::Rectangle<int> bounds);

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
