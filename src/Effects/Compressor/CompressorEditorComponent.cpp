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

    modeMenu = std::make_unique<MenuStepperComponent>(ConfigKeys::EffectEditorMenuStepper,
                                                       indexedNodes(EffectUi::modeLabels(EffectType::Compressor)),
                                                       juce::String(context.patch.getMode(slot)));
    modeMenu->onSelect = [this](const juce::String& id) { context.patch.setMode(slot, id.getIntValue()); };
    ManualAnchor::set(*modeMenu, ManualAnchors::compMode);
    addAndMakeVisible(modeMenu.get());

    detectorMenu = std::make_unique<MenuStepperComponent>(ConfigKeys::EffectEditorMenuStepper,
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

        cells.push_back(std::make_unique<EffectKnobCellComponent>(slot, index, *parameter, table[(size_t) index].name, context));
        addAndMakeVisible(cells.back().get());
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
    const int rows = ((int) cells.size() + gridColumns - 1) / gridColumns;
    return { 0, 0, graphSize + gap + gridColumns * cellWidth + 2 * padding,
             menuRowHeight + juce::jmax(graphSize, rows * cellHeight) + 2 * padding };
}

void CompressorEditorComponent::resized()
{
    auto area = getLocalBounds().reduced(padding);
    auto menuRow = area.removeFromTop(menuRowHeight);

    modeMenu->setBounds(menuRow.removeFromLeft(menuRow.getWidth() / 2).reduced(2));
    detectorMenu->setBounds(menuRow.reduced(2));

    graph->setBounds(area.removeFromLeft(graphSize).withHeight(graphSize));
    area.removeFromLeft(gap);

    for (size_t index = 0; index < cells.size(); ++index)
    {
        const int column = (int) index % gridColumns, row = (int) index / gridColumns;
        const auto cell = juce::Rectangle<int>(area.getX() + column * cellWidth, area.getY() + row * cellHeight, cellWidth, cellHeight);
        cells[index]->setBounds(cell);
    }
}
