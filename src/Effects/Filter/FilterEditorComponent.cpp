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
}

FilterEditorComponent::FilterEditorComponent(const int slotToUse, EffectUiContext& contextToUse)
    : slot(slotToUse),
      context(contextToUse)
{
    setNavigationRole(Role::Level);
    setTitle(EffectConfigs::instanceName(slot));

    typeMenu = std::make_unique<MenuDropdownComponent>(ConfigKeys::EffectsCanvasMenuDropdown,
                                                       indexedNodes(EffectUi::modeLabels(EffectType::Filter)),
                                                       juce::String(context.patch.getMode(slot)));
    typeMenu->onSelect = [this](const juce::String& id) { context.patch.setMode(slot, id.getIntValue()); };
    ManualAnchor::set(*typeMenu, ManualAnchors::filterType);
    addAndMakeVisible(typeMenu.get());

    slopeMenu = std::make_unique<MenuDropdownComponent>(ConfigKeys::EffectsCanvasMenuDropdown,
                                                        indexedNodes(EffectUi::optionLabels(EffectType::Filter, 0)),
                                                        juce::String(context.patch.getOption(slot)));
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
    slopeMenu->setSelectedId(juce::String(context.patch.getOption(slot)));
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
