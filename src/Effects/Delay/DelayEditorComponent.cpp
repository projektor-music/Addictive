/*
  ==============================================================================

    DelayEditorComponent.cpp
    Created: 17 Oct 2026 5:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#include "DelayEditorComponent.h"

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

DelayEditorComponent::DelayEditorComponent(const int slotToUse, EffectUiContext& contextToUse)
    : slot(slotToUse),
      context(contextToUse)
{
    setNavigationRole(Role::Level);
    setTitle(EffectConfigs::instanceName(slot));

    modeMenu = std::make_unique<MenuStepperComponent>(ConfigKeys::EffectEditorMenuStepper,
                                                       indexedNodes(EffectUi::modeLabels(EffectType::Delay)),
                                                       juce::String(context.patch.getMode(slot)));
    modeMenu->onSelect = [this](const juce::String& id) { context.patch.setMode(slot, id.getIntValue()); };
    ManualAnchor::set(*modeMenu, ManualAnchors::delayMode);
    addAndMakeVisible(modeMenu.get());

    timeModeMenu = std::make_unique<MenuStepperComponent>(ConfigKeys::EffectEditorMenuStepper,
                                                         indexedNodes(EffectUi::optionLabels(EffectType::Delay, 0)),
                                                         juce::String(context.patch.getOption(slot)));
    timeModeMenu->onSelect = [this](const juce::String& id) { context.patch.setOption(slot, id.getIntValue()); };
    ManualAnchor::set(*timeModeMenu, ManualAnchors::delayTimeMode);
    addAndMakeVisible(timeModeMenu.get());

    timeline = std::make_unique<DelayVisualizerComponent>(ConfigFactory::getInstance().getEffectFaceConfig(ConfigKeys::EffectFace),
                                                            slot, context);
    addAndMakeVisible(timeline.get());

    auto& apvts = context.parameters.getAudioProcessorValueTreeState();
    const auto& table = EffectParameterSpecs::specsFor(EffectType::Delay);

    for (int index = 0; index < (int) table.size(); ++index)
    {
        auto* parameter = apvts.getParameter(EffectParameterSpecs::parameterId(slot, index));

        if (parameter == nullptr)
            continue;

        cells.push_back(std::make_unique<EffectKnobCellComponent>(slot, index, *parameter, table[(size_t) index].name, context));
        addAndMakeVisible(cells.back().get());
    }

    context.watcher.watch(this, context.domainState.resolve(EffectConfigs::modeID), watchDivisor,
                          [this] { refreshMenusFromState(); });

    context.watcher.watch(this, context.domainState.resolve(EffectConfigs::optionID), watchDivisor, [this]
    {
        refreshMenusFromState();

        // The Time fields print through the time mode, so a mode change alone has to redraw them.
        for (auto& cell : cells)
            cell->repaint();
    });
    // The knob groups this effect's window shows, in reading order.
    layout = std::make_unique<EffectEditorLayout>(*this, EffectType::Delay, std::vector<EffectEditorLayout::Group> {
            { "Time", { "time", "time2", "feedback", "feedback2" } },
            { "Tone", { "lowCut", "highCut", "drive", "diffusion" } },
            { "Modulation", { "modRate", "modDepth" } },
            { "Ducking", { "duckAmount", "duckRelease" } },
            { "Output", { "mix", "width" } },
        }, EffectEditorLayout::Picture::Above);

    std::vector<juce::Component*> cellsByRow;

    for (const auto& cell : cells)
        cellsByRow.push_back(cell.get());

    layout->setCells(cellsByRow);
}

DelayEditorComponent::~DelayEditorComponent()
{
    context.watcher.unwatchAll(this);
}

void DelayEditorComponent::refreshMenusFromState()
{
    modeMenu->setSelectedId(juce::String(context.patch.getMode(slot)));
    timeModeMenu->setSelectedId(juce::String(context.patch.getOption(slot)));
}

juce::Rectangle<int> DelayEditorComponent::getPreferredBounds() const
{
    return layout->preferredBounds();
}

void DelayEditorComponent::resized()
{
    layout->layout(getLocalBounds(), { { modeMenu.get(), 0 }, { timeModeMenu.get(), 0 } }, timeline.get());
}
