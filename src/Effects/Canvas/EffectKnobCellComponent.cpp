/*
  ==============================================================================

    EffectKnobCellComponent.cpp
    Created: 18 Oct 2026 9:45:02pm
    Author:  Projektor

  ==============================================================================
*/

#include "EffectKnobCellComponent.h"

#include "Effects/Canvas/EffectUi.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"
#include "Modulation/ModulationTargets.h"

//==============================================================================

EffectKnobCellComponent::EffectKnobCellComponent(const int slot, const int index, juce::RangedAudioParameter& parameter,
                                                 const juce::String& name, EffectUiContext& context)
{
    setNavigationRole(Role::Transparent);

    knob = std::make_unique<KnobComponent>(ConfigKeys::EffectFaceKnob, parameter, &context.tempo);
    nameLabel = std::make_unique<TextLabelStaticComponent>(ConfigKeys::EffectFaceTextLabelStatic, name);
    editable = std::make_unique<ApvtsEditableParameter>(parameter);
    valueField = std::make_unique<TextLabelDraggableComponent>(ConfigKeys::EffectEditorValueField, *editable, &context.tempo);

    if (context.modulation != nullptr)
    {
        const auto target = ModulationTargets::effectParamTarget(slot, index);
        knob->wireModulation(*context.modulation, target);
        valueField->wireModulation(*context.modulation, target);
    }

    const auto anchor = EffectUi::manualAnchor(EffectConfigs::typeOfSlot(slot), index);
    ManualAnchor::set(*knob, anchor);
    ManualAnchor::set(*valueField, anchor);

    addAndMakeVisible(knob.get());
    addAndMakeVisible(nameLabel.get());
    addAndMakeVisible(valueField.get());
}

void EffectKnobCellComponent::resized()
{
    auto area = getLocalBounds();

    valueField->setBounds(area.removeFromBottom(valueHeight));
    nameLabel->setBounds(area.removeFromBottom(nameHeight));

    // As large as the space above the name allows, so a cell in a grown window carries a grown knob, and
    // never below the configured size, which is what the face's fixed cells hold.
    const auto& knobConfig = ConfigFactory::getInstance().getKnobConfig(ConfigKeys::EffectFaceKnob);
    const int minimum = juce::jmax(knobConfig.getFixedWidth().value_or(40), knobConfig.getFixedHeight().value_or(40));
    const int side = juce::jmax(minimum, juce::jmin(area.getWidth(), area.getHeight()));
    knob->setBounds(area.withSizeKeepingCentre(side, side));
}
