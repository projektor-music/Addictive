/*
  ==============================================================================

    FilterEditorComponent.cpp
    Created: 17 Oct 2026 4:00:00am
    Author:  Projektor

  ==============================================================================
*/

#include "FilterEditorComponent.h"

#include "Core/Parameters/EffectParameterSpecs.h"
#include "Effects/Canvas/EffectUi.h"
#include "Effects/Filter/FilterEffect.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"
#include "Modulation/ModulationTargets.h"

//==============================================================================

namespace
{
    constexpr int watchDivisor = 4;

    /** `labels` as menu nodes whose ids are their indices. */
    std::vector<MenuNode> indexedNodes(const std::vector<juce::String>& labels)
    {
        std::vector<MenuNode> nodes;

        for (size_t index = 0; index < labels.size(); ++index)
        {
            MenuNode node;
            node.label = labels[index];
            node.id = juce::String((int) index);
            nodes.push_back(node);
        }

        return nodes;
    }

    /** `type`'s slopes as menu nodes, each id its frozen FilterSlope number and each label its dB per octave. */
    std::vector<MenuNode> slopeNodes(const FilterType type)
    {
        const auto slopes = FilterEffect::slopesFor(type);
        const auto labels = EffectUi::optionLabels(EffectType::Filter, (int) type);
        std::vector<MenuNode> nodes;

        for (size_t index = 0; index < slopes.size() && index < labels.size(); ++index)
        {
            MenuNode node;
            node.label = labels[index];
            node.id = juce::String((int) slopes[index]);
            nodes.push_back(node);
        }

        return nodes;
    }

    /** `slot`'s type and the slope it runs. */
    std::pair<FilterType, FilterSlope> typeAndSlope(EffectsPatch& patch, const int slot)
    {
        const auto type = (FilterType) juce::jlimit(0, (int) FilterType::Peak, patch.getMode(slot));
        const auto stored = (FilterSlope) juce::jlimit(0, (int) FilterSlope::Slope48, patch.getOption(slot));
        return { type, FilterEffect::effectiveSlope(type, stored) };
    }
}

FilterEditorComponent::FilterEditorComponent(const int slotToUse, EffectUiContext& contextToUse)
    : slot(slotToUse),
      context(contextToUse)
{
    setNavigationRole(Role::Level);
    setTitle(EffectConfigs::instanceName(slot));

    typeMenu = std::make_unique<MenuStepperComponent>(ConfigKeys::EffectEditorMenuStepper,
                                                       indexedNodes(EffectUi::modeLabels(EffectType::Filter)),
                                                       juce::String(context.patch.getMode(slot)));
    typeMenu->onSelect = [this](const juce::String& id) { context.patch.setMode(slot, id.getIntValue()); };
    ManualAnchor::set(*typeMenu, ManualAnchors::filterType);
    addAndMakeVisible(typeMenu.get());

    const auto [type, slope] = typeAndSlope(context.patch, slot);
    slopeMenu = std::make_unique<MenuStepperComponent>(ConfigKeys::EffectEditorMenuStepper, slopeNodes(type),
                                                        juce::String((int) slope));
    slopeMenu->onSelect = [this](const juce::String& id) { context.patch.setOption(slot, id.getIntValue()); };
    ManualAnchor::set(*slopeMenu, ManualAnchors::filterSlope);
    addAndMakeVisible(slopeMenu.get());

    response = std::make_unique<FilterVisualizerComponent>(ConfigFactory::getInstance().getEffectFaceConfig(ConfigKeys::EffectFace),
                                                           slot, context);
    addAndMakeVisible(response.get());

    auto& apvts = context.parameters.getAudioProcessorValueTreeState();
    const auto& table = EffectParameterSpecs::specsFor(EffectType::Filter);

    for (int index = 0; index < (int) table.size(); ++index)
    {
        auto* parameter = apvts.getParameter(EffectParameterSpecs::parameterId(slot, index));

        if (parameter == nullptr)
            continue;

        auto knob = std::make_unique<KnobComponent>(ConfigKeys::EffectFaceKnob, *parameter, &context.tempo);

        if (context.modulation != nullptr)
            knob->wireModulation(*context.modulation, ModulationTargets::effectParamTarget(slot, index));

        ManualAnchor::set(*knob, EffectUi::manualAnchor(EffectType::Filter, index));
        addAndMakeVisible(knob.get());
        knobs.push_back(std::move(knob));

        auto label = std::make_unique<TextLabelStaticComponent>(ConfigKeys::EffectFaceTextLabelStatic, table[(size_t) index].name);
        addAndMakeVisible(label.get());
        labels.push_back(std::move(label));
    }

    for (const auto& id : { EffectConfigs::modeID, EffectConfigs::optionID })
        context.watcher.watch(this, context.domainState.resolve(id), watchDivisor, [this] { refreshMenusFromState(); });
}

FilterEditorComponent::~FilterEditorComponent()
{
    context.watcher.unwatchAll(this);
}

void FilterEditorComponent::refreshMenusFromState()
{
    typeMenu->setSelectedId(juce::String(context.patch.getMode(slot)));

    const auto [type, slope] = typeAndSlope(context.patch, slot);
    slopeMenu->setNodes(slopeNodes(type));
    slopeMenu->setSelectedId(juce::String((int) slope));
}

juce::Rectangle<int> FilterEditorComponent::getPreferredBounds() const
{
    return { 0, 0, 8 * cellWidth + 2 * padding, menuRowHeight + responseHeight + cellHeight + 2 * padding };
}

void FilterEditorComponent::resized()
{
    auto area = getLocalBounds().reduced(padding);
    auto menuRow = area.removeFromTop(menuRowHeight);

    typeMenu->setBounds(menuRow.removeFromLeft(menuRow.getWidth() / 2).reduced(2));
    slopeMenu->setBounds(menuRow.reduced(2));

    response->setBounds(area.removeFromTop(responseHeight).withSizeKeepingCentre(320, responseHeight));

    const auto& knobConfig = ConfigFactory::getInstance().getKnobConfig(ConfigKeys::EffectFaceKnob);
    const int knobWidth = knobConfig.getFixedWidth().value_or(40);
    const int knobHeight = knobConfig.getFixedHeight().value_or(40);

    for (size_t index = 0; index < knobs.size(); ++index)
    {
        auto cell = juce::Rectangle<int>(area.getX() + (int) index * cellWidth, area.getY(), cellWidth, cellHeight);
        labels[index]->setBounds(cell.removeFromBottom(labelHeight));
        knobs[index]->setBounds(cell.withSizeKeepingCentre(knobWidth, knobHeight));
    }
}
