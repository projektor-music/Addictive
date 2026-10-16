/*
  ==============================================================================

    GenericEffectEditorComponent.cpp
    Created: 17 Oct 2026 2:00:00am
    Author:  Projektor

  ==============================================================================
*/

#include "GenericEffectEditorComponent.h"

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

GenericEffectEditorComponent::GenericEffectEditorComponent(const int slotToUse, EffectUiContext& contextToUse)
    : slot(slotToUse),
      context(contextToUse),
      type(EffectConfigs::typeOfSlot(slotToUse))
{
    setNavigationRole(Role::Level);
    setTitle(EffectConfigs::instanceName(slot));

    const auto modes = EffectUi::modeLabels(type);
    const int mode = context.patch.getMode(slot);

    if (! modes.empty())
    {
        modeMenu = std::make_unique<MenuDropdownComponent>(ConfigKeys::EffectsCanvasMenuDropdown, indexedNodes(modes),
                                                           juce::String(mode));
        modeMenu->onSelect = [this](const juce::String& id)
        {
            context.patch.setMode(slot, id.getIntValue());
            refreshMenusFromState();
        };
        ManualAnchor::set(*modeMenu, ManualAnchors::effectEditorMode);
        addAndMakeVisible(modeMenu.get());
    }

    if (EffectUi::optionTitle(type).isNotEmpty())
    {
        optionMenu = std::make_unique<MenuDropdownComponent>(ConfigKeys::EffectsCanvasMenuDropdown, std::vector<MenuNode> {});
        optionMenu->onSelect = [this](const juce::String& id)
        {
            context.patch.setOption(slot, EffectUi::optionValueForIndex(type, id.getIntValue()));
        };
        ManualAnchor::set(*optionMenu, ManualAnchors::effectEditorOption);
        addAndMakeVisible(optionMenu.get());
    }

    auto& apvts = context.parameters.getAudioProcessorValueTreeState();
    const auto& table = EffectParameterSpecs::specsFor(type);

    for (int index = 0; index < (int) table.size(); ++index)
    {
        auto* parameter = apvts.getParameter(EffectParameterSpecs::parameterId(slot, index));

        if (parameter == nullptr)
            continue;

        auto knob = std::make_unique<KnobComponent>(ConfigKeys::EffectFaceKnob, *parameter, &context.tempo);

        if (context.modulation != nullptr)
            knob->wireModulation(*context.modulation, ModulationTargets::effectParamTarget(slot, index));

        ManualAnchor::set(*knob, EffectUi::manualAnchor(type, index));
        addAndMakeVisible(knob.get());
        knobs.push_back(std::move(knob));

        auto label = std::make_unique<TextLabelStaticComponent>(ConfigKeys::EffectFaceTextLabelStatic, table[(size_t) index].name);
        addAndMakeVisible(label.get());
        labels.push_back(std::move(label));
    }

    refreshMenusFromState();

    context.watcher.watch(this, context.domainState.resolve(EffectConfigs::modeID), watchDivisor,
                          [this] { refreshMenusFromState(); });
    context.watcher.watch(this, context.domainState.resolve(EffectConfigs::optionID), watchDivisor,
                          [this] { refreshMenusFromState(); });
}

GenericEffectEditorComponent::~GenericEffectEditorComponent()
{
    context.watcher.unwatchAll(this);
}

void GenericEffectEditorComponent::setOptionItems(const int mode)
{
    if (optionMenu == nullptr)
        return;

    optionMenu->setNodes(indexedNodes(EffectUi::optionLabels(type, mode)));
    shownMode = mode;
}

void GenericEffectEditorComponent::refreshMenusFromState()
{
    const int mode = context.patch.getMode(slot);

    if (modeMenu != nullptr)
        modeMenu->setSelectedId(juce::String(mode));

    if (optionMenu != nullptr)
    {
        if (mode != shownMode)
            setOptionItems(mode);

        optionMenu->setSelectedId(juce::String(EffectUi::indexForOptionValue(type, context.patch.getOption(slot))));
    }
}

juce::Rectangle<int> GenericEffectEditorComponent::getPreferredBounds() const
{
    const int rows = juce::jmax(1, ((int) knobs.size() + columns - 1) / columns);
    return { 0, 0, columns * cellWidth + 2 * padding, menuRowHeight + rows * cellHeight + 2 * padding };
}

void GenericEffectEditorComponent::resized()
{
    auto area = getLocalBounds().reduced(padding);
    auto menuRow = area.removeFromTop(menuRowHeight);

    if (modeMenu != nullptr)
        modeMenu->setBounds(menuRow.removeFromLeft(menuRow.getWidth() / 2).reduced(2));

    if (optionMenu != nullptr)
        optionMenu->setBounds(menuRow.reduced(2));

    const auto& knobConfig = ConfigFactory::getInstance().getKnobConfig(ConfigKeys::EffectFaceKnob);
    const int knobWidth = knobConfig.getFixedWidth().value_or(40);
    const int knobHeight = knobConfig.getFixedHeight().value_or(40);

    for (size_t index = 0; index < knobs.size(); ++index)
    {
        const int column = (int) index % columns;
        const int row = (int) index / columns;
        auto cell = juce::Rectangle<int>(area.getX() + column * cellWidth, area.getY() + row * cellHeight, cellWidth, cellHeight);

        labels[index]->setBounds(cell.removeFromBottom(labelHeight));
        knobs[index]->setBounds(cell.withSizeKeepingCentre(knobWidth, knobHeight));
    }
}
