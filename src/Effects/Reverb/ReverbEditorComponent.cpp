/*
  ==============================================================================

    ReverbEditorComponent.cpp
    Created: 17 Oct 2026 7:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#include "ReverbEditorComponent.h"

#include "Core/Parameters/EffectParameterSpecs.h"
#include "Effects/Canvas/EffectUi.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

#include <utility>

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

ReverbEditorComponent::ReverbEditorComponent(const int slotToUse, EffectUiContext& contextToUse)
    : slot(slotToUse),
      context(contextToUse)
{
    setNavigationRole(Role::Level);
    setTitle(EffectConfigs::instanceName(slot));

    modeMenu = std::make_unique<MenuStepperComponent>(ConfigKeys::EffectEditorMenuStepper, indexedNodes(EffectUi::modeLabels(EffectType::Reverb)),
                                                       juce::String(context.patch.getMode(slot)));

    // Each mode lists its own tonalities, so a mode change starts from its first.
    modeMenu->onSelect = [this](const juce::String& id)
    {
        context.patch.setMode(slot, id.getIntValue());
        context.patch.setOption(slot, 0);
    };
    ManualAnchor::set(*modeMenu, ManualAnchors::reverbMode);
    addAndMakeVisible(modeMenu.get());

    listedMode = context.patch.getMode(slot);
    tonalityMenu = std::make_unique<MenuStepperComponent>(ConfigKeys::EffectEditorMenuStepper,
                                                           indexedNodes(EffectUi::optionLabels(EffectType::Reverb, listedMode)),
                                                           juce::String(context.patch.getOption(slot)));
    tonalityMenu->onSelect = [this](const juce::String& id) { context.patch.setOption(slot, id.getIntValue()); };
    ManualAnchor::set(*tonalityMenu, ManualAnchors::reverbTonality);
    addAndMakeVisible(tonalityMenu.get());

    view = std::make_unique<ReverbVisualizerComponent>(ConfigFactory::getInstance().getEffectFaceConfig(ConfigKeys::EffectFace), slot, context);
    addAndMakeVisible(view.get());

    auto& apvts = context.parameters.getAudioProcessorValueTreeState();
    const auto& table = EffectParameterSpecs::specsFor(EffectType::Reverb);

    for (int index = 0; index < (int) table.size(); ++index)
    {
        auto* parameter = apvts.getParameter(EffectParameterSpecs::parameterId(slot, index));
        cells.push_back(nullptr);

        if (parameter == nullptr)
            continue;

        cells.back() = std::make_unique<EffectKnobCellComponent>(slot, index, *parameter, table[(size_t) index].name, context);
        addAndMakeVisible(cells.back().get());
    }

    refreshFromState();

    for (const auto& id : { EffectConfigs::modeID, EffectConfigs::optionID })
        context.watcher.watch(this, context.domainState.resolve(id), watchDivisor, [this] { refreshFromState(); });
    // The knob groups this effect's window shows, in reading order.
    layout = std::make_unique<EffectEditorLayout>(*this, EffectType::Reverb, std::vector<EffectEditorLayout::Group> {
            { "Global", { "mix", "preDelay", "size", "width", "balance", "shimmer" } },
            { "Early", { "erSize", "erDiffusion", "erLowCut", "erHighCut" } },
            { "Late", { "decay", "diffusion", "damping", "bassDecay", "modRate", "modDepth", "lowCut", "highCut" } },
            { "Ducking", { "duckAmount", "duckRelease" } },
        }, EffectEditorLayout::Picture::Above);

    std::vector<juce::Component*> cellsByRow;

    for (const auto& cell : cells)
        cellsByRow.push_back(cell.get());

    layout->setCells(cellsByRow);
}

ReverbEditorComponent::~ReverbEditorComponent()
{
    context.watcher.unwatchAll(this);
}

void ReverbEditorComponent::refreshFromState()
{
    const int mode = context.patch.getMode(slot);

    if (mode != listedMode)
    {
        tonalityMenu->setNodes(indexedNodes(EffectUi::optionLabels(EffectType::Reverb, mode)));
        listedMode = mode;
    }

    modeMenu->setSelectedId(juce::String(mode));
    tonalityMenu->setSelectedId(juce::String(context.patch.getOption(slot)));

    const bool shimmer = mode == (int) ReverbMode::Shimmer;

    if (cells.size() > (size_t) shimmerRow && cells[(size_t) shimmerRow] != nullptr)
        cells[(size_t) shimmerRow]->setVisible(shimmer);
}

juce::Rectangle<int> ReverbEditorComponent::getPreferredBounds() const
{
    return layout->preferredBounds();
}

void ReverbEditorComponent::resized()
{
    layout->layout(getLocalBounds(), { { modeMenu.get(), 0 }, { tonalityMenu.get(), 0 } }, view.get());
}
