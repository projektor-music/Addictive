/*
  ==============================================================================

    EqEditorComponent.cpp
    Created: 17 Oct 2026 9:00:00am
    Author:  Projektor

  ==============================================================================
*/

#include "EqEditorComponent.h"

#include "Core/Parameters/EffectParameterSpecs.h"
#include "Effects/Canvas/EffectUi.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"
#include "Modulation/ModulationTargets.h"

//==============================================================================

EqEditorComponent::EqEditorComponent(const int slot, EffectUiContext& context)
{
    setNavigationRole(Role::Level);
    setTitle(EffectConfigs::instanceName(slot));

    curve = std::make_unique<EqCurveEditorComponent>(ConfigFactory::getInstance().getEffectFaceConfig(ConfigKeys::EffectFace), slot, context);
    addAndMakeVisible(curve.get());

    auto& apvts = context.parameters.getAudioProcessorValueTreeState();
    const auto& table = EffectParameterSpecs::specsFor(EffectType::Eq);

    // Output and Gain Scale, the two rows after the 24 band rows.
    for (size_t global = 0; global < globals.size(); ++global)
    {
        const int index = 3 * EffectConfigs::eqBandCount + (int) global;
        auto* parameter = apvts.getParameter(EffectParameterSpecs::parameterId(slot, index));

        if (parameter == nullptr)
            continue;

        globals[global] = std::make_unique<KnobComponent>(ConfigKeys::EffectFaceKnob, *parameter, &context.tempo);

        if (context.modulation != nullptr)
            globals[global]->wireModulation(*context.modulation, ModulationTargets::effectParamTarget(slot, index));

        ManualAnchor::set(*globals[global], EffectUi::manualAnchor(EffectType::Eq, index));
        addAndMakeVisible(globals[global].get());

        globalLabels[global] = std::make_unique<TextLabelStaticComponent>(ConfigKeys::EffectFaceTextLabelStatic, table[(size_t) index].name);
        addAndMakeVisible(globalLabels[global].get());
    }

    strip = std::make_unique<EqBandStripComponent>(slot, context);
    addAndMakeVisible(strip.get());
}

juce::Rectangle<int> EqEditorComponent::getPreferredBounds() const
{
    return { 0, 0, curveWidth + EqBandStripComponent::columnWidth + 2 * padding,
             curveHeight + gap + strip->getPreferredHeight() + 2 * padding };
}

void EqEditorComponent::resized()
{
    auto area = getLocalBounds().reduced(padding);
    auto top = area.removeFromTop(curveHeight);

    curve->setBounds(top.removeFromLeft(curveWidth));

    const auto& knobConfig = ConfigFactory::getInstance().getKnobConfig(ConfigKeys::EffectFaceKnob);
    const int knobWidth = knobConfig.getFixedWidth().value_or(40);
    const int knobHeight = knobConfig.getFixedHeight().value_or(40);

    for (size_t global = 0; global < globals.size(); ++global)
    {
        auto cell = top.removeFromTop(EqBandStripComponent::cellHeight);

        if (globals[global] == nullptr)
            continue;

        globalLabels[global]->setBounds(cell.removeFromBottom(EqBandStripComponent::labelHeight));
        globals[global]->setBounds(cell.withSizeKeepingCentre(knobWidth, knobHeight));
    }

    area.removeFromTop(gap);
    strip->setBounds(area.removeFromTop(strip->getPreferredHeight()).removeFromLeft(curveWidth));
}
