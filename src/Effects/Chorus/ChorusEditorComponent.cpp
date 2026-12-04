/*
  ==============================================================================

    ChorusEditorComponent.cpp
    Created: 17 Oct 2026 3:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#include "ChorusEditorComponent.h"

#include "Core/Parameters/EffectParameterSpecs.h"
#include "Effects/Canvas/EffectUi.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

//==============================================================================

namespace
{
    constexpr int watchDivisor = 4;
    constexpr float disabledAlpha = 0.4f;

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

ChorusEditorComponent::ChorusEditorComponent(const int slotToUse, EffectUiContext& contextToUse)
    : slot(slotToUse),
      context(contextToUse)
{
    setNavigationRole(Role::Level);
    setTitle(EffectConfigs::instanceName(slot));

    modeMenu = std::make_unique<MenuStepperComponent>(ConfigKeys::EffectEditorMenuStepper,
                                                       indexedNodes(EffectUi::modeLabels(EffectType::Chorus)),
                                                       juce::String(context.patch.getMode(slot)));
    modeMenu->onSelect = [this](const juce::String& id) { context.patch.setMode(slot, id.getIntValue()); };
    ManualAnchor::set(*modeMenu, ManualAnchors::chorusMode);
    addAndMakeVisible(modeMenu.get());

    // The menu lists voice counts from two, so its indices and the stored count differ by the first count.
    voicesMenu = std::make_unique<MenuStepperComponent>(ConfigKeys::EffectEditorMenuStepper,
                                                         indexedNodes(EffectUi::optionLabels(EffectType::Chorus, 0)),
                                                         juce::String(EffectUi::indexForOptionValue(EffectType::Chorus, context.patch.getOption(slot))));
    voicesMenu->onSelect = [this](const juce::String& id)
    {
        context.patch.setOption(slot, EffectUi::optionValueForIndex(EffectType::Chorus, id.getIntValue()));
    };
    ManualAnchor::set(*voicesMenu, ManualAnchors::chorusVoices);
    addAndMakeVisible(voicesMenu.get());

    voiceView = std::make_unique<ChorusVisualizerComponent>(ConfigFactory::getInstance().getEffectFaceConfig(ConfigKeys::EffectFace),
                                                            slot, context);
    addAndMakeVisible(voiceView.get());

    auto& apvts = context.parameters.getAudioProcessorValueTreeState();
    const auto& table = EffectParameterSpecs::specsFor(EffectType::Chorus);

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

    refreshMenusFromState();
    // The knob groups this effect's window shows, in reading order.
    layout = std::make_unique<EffectEditorLayout>(*this, EffectType::Chorus, std::vector<EffectEditorLayout::Group> {
            { "Motion", { "rate", "depth", "drift" } },
            { "Voices", { "delay", "feedback", "spread", "character" } },
            { "Tone", { "lowCut", "highCut" } },
            { "Output", { "mix" } },
        }, EffectEditorLayout::Picture::Above);

    std::vector<juce::Component*> cellsByRow;

    for (const auto& cell : cells)
        cellsByRow.push_back(cell.get());

    layout->setCells(cellsByRow);
}

ChorusEditorComponent::~ChorusEditorComponent()
{
    context.watcher.unwatchAll(this);
}

void ChorusEditorComponent::refreshMenusFromState()
{
    modeMenu->setSelectedId(juce::String(context.patch.getMode(slot)));
    voicesMenu->setSelectedId(juce::String(EffectUi::indexForOptionValue(EffectType::Chorus, context.patch.getOption(slot))));

    // Only Multi reads the voice count.
    const bool multi = (ChorusMode) context.patch.getMode(slot) == ChorusMode::Multi;
    voicesMenu->setEnabled(multi);
    voicesMenu->setAlpha(multi ? 1.0f : disabledAlpha);
}

juce::Rectangle<int> ChorusEditorComponent::getPreferredBounds() const
{
    return layout->preferredBounds();
}

void ChorusEditorComponent::resized()
{
    layout->layout(getLocalBounds(), { { modeMenu.get(), 0 }, { voicesMenu.get(), 0 } }, voiceView.get());
}
