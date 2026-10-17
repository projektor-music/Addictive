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
#include "Modulation/ModulationTargets.h"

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

        auto knob = std::make_unique<KnobComponent>(ConfigKeys::EffectFaceKnob, *parameter, &context.tempo);

        if (context.modulation != nullptr)
            knob->wireModulation(*context.modulation, ModulationTargets::effectParamTarget(slot, index));

        ManualAnchor::set(*knob, EffectUi::manualAnchor(EffectType::Chorus, index));
        addAndMakeVisible(knob.get());
        knobs.push_back(std::move(knob));

        auto label = std::make_unique<TextLabelStaticComponent>(ConfigKeys::EffectFaceTextLabelStatic, table[(size_t) index].name);
        addAndMakeVisible(label.get());
        labels.push_back(std::move(label));
    }

    for (const auto& id : { EffectConfigs::modeID, EffectConfigs::optionID })
        context.watcher.watch(this, context.domainState.resolve(id), watchDivisor, [this] { refreshMenusFromState(); });

    refreshMenusFromState();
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
    return { 0, 0, columns * cellWidth + 2 * padding, menuRowHeight + viewHeight + 2 * cellHeight + 2 * padding };
}

void ChorusEditorComponent::resized()
{
    auto area = getLocalBounds().reduced(padding);
    auto menuRow = area.removeFromTop(menuRowHeight);

    modeMenu->setBounds(menuRow.removeFromLeft(menuRow.getWidth() / 2).reduced(2));
    voicesMenu->setBounds(menuRow.reduced(2));

    voiceView->setBounds(area.removeFromTop(viewHeight).withSizeKeepingCentre(viewWidth, viewHeight));

    const auto& knobConfig = ConfigFactory::getInstance().getKnobConfig(ConfigKeys::EffectFaceKnob);
    const int knobWidth = knobConfig.getFixedWidth().value_or(40);
    const int knobHeight = knobConfig.getFixedHeight().value_or(40);

    for (size_t index = 0; index < knobs.size(); ++index)
    {
        const int column = (int) index % columns, row = (int) index / columns;
        auto cell = juce::Rectangle<int>(area.getX() + column * cellWidth, area.getY() + row * cellHeight, cellWidth, cellHeight);
        labels[index]->setBounds(cell.removeFromBottom(labelHeight));
        knobs[index]->setBounds(cell.withSizeKeepingCentre(knobWidth, knobHeight));
    }
}
