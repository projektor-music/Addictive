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
    // The knob groups this effect's window shows, in reading order.
    layout = std::make_unique<EffectEditorLayout>(*this, EffectType::Compressor, std::vector<EffectEditorLayout::Group> {
            { "Downward", { "threshold", "ratio" } },
            { "Upward", { "upThreshold", "upRatio" } },
            { "Timing", { "attack", "release", "knee" } },
            { "Detector", { "detectorLowCut", "stereoLink" } },
            { "Output", { "makeup", "mix" } },
        }, EffectEditorLayout::Picture::Beside);

    std::vector<juce::Component*> cellsByRow;

    for (const auto& cell : cells)
        cellsByRow.push_back(cell.get());

    layout->setCells(cellsByRow);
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
    return layout->preferredBounds();
}

void CompressorEditorComponent::resized()
{
    layout->layout(getLocalBounds(), { { modeMenu.get(), 0 }, { detectorMenu.get(), 0 } }, graph.get());
}
