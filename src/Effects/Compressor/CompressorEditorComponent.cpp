/*
  ==============================================================================

    CompressorEditorComponent.cpp
    Created: 17 Oct 2026 11:00:00am
    Author:  Projektor

  ==============================================================================
*/

#include "CompressorEditorComponent.h"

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

CompressorEditorComponent::CompressorEditorComponent(const int slotToUse, EffectUiContext& contextToUse)
    : slot(slotToUse),
      context(contextToUse)
{
    setNavigationRole(Role::Level);
    setTitle(EffectConfigs::instanceName(slot));

    modeMenu = std::make_unique<MenuDropdownComponent>(ConfigKeys::EffectsCanvasMenuDropdown,
                                                       indexedNodes(EffectUi::modeLabels(EffectType::Compressor)),
                                                       juce::String(context.patch.getMode(slot)));
    modeMenu->onSelect = [this](const juce::String& id) { context.patch.setMode(slot, id.getIntValue()); };
    ManualAnchor::set(*modeMenu, ManualAnchors::compMode);
    addAndMakeVisible(modeMenu.get());

    detectorMenu = std::make_unique<MenuDropdownComponent>(ConfigKeys::EffectsCanvasMenuDropdown,
                                                           indexedNodes(EffectUi::optionLabels(EffectType::Compressor, 0)),
                                                           juce::String(context.patch.getOption(slot)));
    detectorMenu->onSelect = [this](const juce::String& id) { context.patch.setOption(slot, id.getIntValue()); };
    ManualAnchor::set(*detectorMenu, ManualAnchors::compDetector);
    addAndMakeVisible(detectorMenu.get());

    graph = std::make_unique<CompressorGraphComponent>(ConfigFactory::getInstance().getEffectFaceConfig(ConfigKeys::EffectFace),
                                                       slot, context, true);
    addAndMakeVisible(graph.get());

    auto& apvts = context.parameters.getAudioProcessorValueTreeState();
    const auto& table = EffectParameterSpecs::specsFor(EffectType::Compressor);

    for (int index = 0; index < (int) table.size(); ++index)
    {
        auto* parameter = apvts.getParameter(EffectParameterSpecs::parameterId(slot, index));

        if (parameter == nullptr)
            continue;

        auto knob = std::make_unique<KnobComponent>(ConfigKeys::EffectFaceKnob, *parameter, &context.tempo);

        if (context.modulation != nullptr)
            knob->wireModulation(*context.modulation, ModulationTargets::effectParamTarget(slot, index));

        ManualAnchor::set(*knob, EffectUi::manualAnchor(EffectType::Compressor, index));
        addAndMakeVisible(knob.get());
        knobs.push_back(std::move(knob));

        auto label = std::make_unique<TextLabelStaticComponent>(ConfigKeys::EffectFaceTextLabelStatic, table[(size_t) index].name);
        addAndMakeVisible(label.get());
        labels.push_back(std::move(label));
    }

    for (const auto& id : { EffectConfigs::modeID, EffectConfigs::optionID })
        context.watcher.watch(this, context.domainState.resolve(id), watchDivisor, [this] { refreshMenusFromState(); });
}

CompressorEditorComponent::~CompressorEditorComponent()
{
    context.watcher.unwatchAll(this);
}

void CompressorEditorComponent::refreshMenusFromState()
{
    modeMenu->setSelectedId(juce::String(context.patch.getMode(slot)));
    detectorMenu->setSelectedId(juce::String(context.patch.getOption(slot)));
}

juce::Rectangle<int> CompressorEditorComponent::getPreferredBounds() const
{
    return { 0, 0, graphSize + gap + gridColumns * cellWidth + 2 * padding, menuRowHeight + graphSize + 2 * padding };
}

void CompressorEditorComponent::resized()
{
    auto area = getLocalBounds().reduced(padding);
    auto menuRow = area.removeFromTop(menuRowHeight);

    modeMenu->setBounds(menuRow.removeFromLeft(menuRow.getWidth() / 2).reduced(2));
    detectorMenu->setBounds(menuRow.reduced(2));

    graph->setBounds(area.removeFromLeft(graphSize).withHeight(graphSize));
    area.removeFromLeft(gap);

    const auto& knobConfig = ConfigFactory::getInstance().getKnobConfig(ConfigKeys::EffectFaceKnob);
    const int knobWidth = knobConfig.getFixedWidth().value_or(40);
    const int knobHeight = knobConfig.getFixedHeight().value_or(40);

    for (size_t index = 0; index < knobs.size(); ++index)
    {
        const int column = (int) index % gridColumns, row = (int) index / gridColumns;
        auto cell = juce::Rectangle<int>(area.getX() + column * cellWidth, area.getY() + row * cellHeight, cellWidth, cellHeight);
        labels[index]->setBounds(cell.removeFromBottom(labelHeight));
        knobs[index]->setBounds(cell.withSizeKeepingCentre(knobWidth, knobHeight));
    }
}
