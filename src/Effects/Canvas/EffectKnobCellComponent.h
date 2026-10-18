/*
  ==============================================================================

    EffectKnobCellComponent.h
    Created: 18 Oct 2026 9:45:02pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/ApvtsEditableParameter.h"
#include "Effects/Canvas/EffectUiContext.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Interactive/TextLabelDraggableComponent.h"
#include "Graphics/Components/InteractiveSlider/KnobComponent.h"

#include <memory>

//==============================================================================
/** One effect parameter in an editor window: its knob, its name below it and a draggable value field below that, both controls on one modulation target. Message thread. */
class EffectKnobCellComponent final : public BaseComponent
{
public:
    /** Builds the three for table row `index` of `slot`, labelled `name`; `parameter` and `context` must outlive it. */
    EffectKnobCellComponent(int slot, int index, juce::RangedAudioParameter& parameter, const juce::String& name,
                            EffectUiContext& context);

    /** The value row off the bottom, the name above it, and the knob centred in the rest. */
    void resized() override;

    static constexpr int nameHeight = 14, valueHeight = 16;

    /** The height every editor gives a cell: the 64 px knob-and-name cell plus the value row. */
    static constexpr int cellHeight = 64 + valueHeight;

private:
    // First, so it outlives the field listening to it; members are destroyed in reverse declaration order.
    std::unique_ptr<ApvtsEditableParameter> editable;

    std::unique_ptr<KnobComponent> knob;
    std::unique_ptr<TextLabelStaticComponent> nameLabel;
    std::unique_ptr<TextLabelDraggableComponent> valueField;
};
