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
    return { 0, 0, columns * cellWidth + 2 * padding, menuRowHeight + timelineHeight + 2 * cellHeight + 2 * padding };
}

void DelayEditorComponent::resized()
{
    auto area = getLocalBounds().reduced(padding);
    auto menuRow = area.removeFromTop(menuRowHeight);

    modeMenu->setBounds(menuRow.removeFromLeft(menuRow.getWidth() / 2).reduced(2));
    timeModeMenu->setBounds(menuRow.reduced(2));

    timeline->setBounds(area.removeFromTop(timelineHeight).withSizeKeepingCentre(timelineWidth, timelineHeight));

    for (size_t index = 0; index < cells.size(); ++index)
    {
        const int column = (int) index % columns, row = (int) index / columns;
        const auto cell = juce::Rectangle<int>(area.getX() + column * cellWidth, area.getY() + row * cellHeight, cellWidth, cellHeight);
        cells[index]->setBounds(cell);
    }
}
