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
    for (size_t global = 0; global < globalCells.size(); ++global)
    {
        const int index = 3 * EffectConfigs::eqBandCount + (int) global;
        auto* parameter = apvts.getParameter(EffectParameterSpecs::parameterId(slot, index));

        if (parameter == nullptr)
            continue;

        globalCells[global] = std::make_unique<EffectKnobCellComponent>(slot, index, *parameter, table[(size_t) index].name, context);
        addAndMakeVisible(globalCells[global].get());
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

    for (auto& cell : globalCells)
    {
        const auto bounds = top.removeFromTop(EqBandStripComponent::cellHeight);

        if (cell != nullptr)
            cell->setBounds(bounds);
    }

    area.removeFromTop(gap);
    strip->setBounds(area.removeFromTop(strip->getPreferredHeight()).removeFromLeft(curveWidth));
}
