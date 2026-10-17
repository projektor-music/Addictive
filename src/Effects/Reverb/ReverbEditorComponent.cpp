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
#include "Modulation/ModulationTargets.h"

#include <utility>

//==============================================================================

namespace
{
    constexpr int watchDivisor = 4;

    /** The modes the menu lists until Shimmer, Gated and Reverse are built: Room .. Ambient. */
    constexpr int listedModeCount = 6;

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

    /** Table row `index`'s section (0 Global, 1 Early, 2 Late, 3 Ducking) and column within it. */
    std::pair<int, int> cellOf(const int index) noexcept
    {
        if (index <= 4)  return { 0, index };
        if (index <= 8)  return { 1, index - 5 };
        if (index <= 16) return { 2, index - 9 };
        if (index <= 18) return { 3, index - 17 };
        return { 0, 5 };
    }
}

ReverbEditorComponent::ReverbEditorComponent(const int slotToUse, EffectUiContext& contextToUse)
    : slot(slotToUse),
      context(contextToUse)
{
    setNavigationRole(Role::Level);
    setTitle(EffectConfigs::instanceName(slot));

    auto modeLabels = EffectUi::modeLabels(EffectType::Reverb);
    modeLabels.resize(listedModeCount);

    modeMenu = std::make_unique<MenuDropdownComponent>(ConfigKeys::EffectsCanvasMenuDropdown, indexedNodes(modeLabels),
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
    tonalityMenu = std::make_unique<MenuDropdownComponent>(ConfigKeys::EffectsCanvasMenuDropdown,
                                                           indexedNodes(EffectUi::optionLabels(EffectType::Reverb, listedMode)),
                                                           juce::String(context.patch.getOption(slot)));
    tonalityMenu->onSelect = [this](const juce::String& id) { context.patch.setOption(slot, id.getIntValue()); };
    ManualAnchor::set(*tonalityMenu, ManualAnchors::reverbTonality);
    addAndMakeVisible(tonalityMenu.get());

    view = std::make_unique<ReverbVisualizerComponent>(ConfigFactory::getInstance().getEffectFaceConfig(ConfigKeys::EffectFace), slot, context);
    addAndMakeVisible(view.get());

    static const char* const titles[4] { "Global", "Early", "Late", "Ducking" };

    for (size_t section = 0; section < sectionTitles.size(); ++section)
    {
        sectionTitles[section] = std::make_unique<TextLabelStaticComponent>(ConfigKeys::EffectFaceTextLabelStatic, titles[section]);
        addAndMakeVisible(sectionTitles[section].get());
    }

    auto& apvts = context.parameters.getAudioProcessorValueTreeState();
    const auto& table = EffectParameterSpecs::specsFor(EffectType::Reverb);

    for (int index = 0; index < (int) table.size(); ++index)
    {
        auto* parameter = apvts.getParameter(EffectParameterSpecs::parameterId(slot, index));
        knobs.push_back(nullptr);
        labels.push_back(nullptr);

        if (parameter == nullptr)
            continue;

        auto knob = std::make_unique<KnobComponent>(ConfigKeys::EffectFaceKnob, *parameter, &context.tempo);

        if (context.modulation != nullptr)
            knob->wireModulation(*context.modulation, ModulationTargets::effectParamTarget(slot, index));

        ManualAnchor::set(*knob, EffectUi::manualAnchor(EffectType::Reverb, index));
        addAndMakeVisible(knob.get());
        knobs.back() = std::move(knob);

        labels.back() = std::make_unique<TextLabelStaticComponent>(ConfigKeys::EffectFaceTextLabelStatic, table[(size_t) index].name);
        addAndMakeVisible(labels.back().get());
    }

    refreshFromState();

    for (const auto& id : { EffectConfigs::modeID, EffectConfigs::optionID })
        context.watcher.watch(this, context.domainState.resolve(id), watchDivisor, [this] { refreshFromState(); });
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

    if (knobs.size() > (size_t) shimmerRow && knobs[(size_t) shimmerRow] != nullptr)
    {
        knobs[(size_t) shimmerRow]->setVisible(shimmer);
        labels[(size_t) shimmerRow]->setVisible(shimmer);
    }
}

juce::Rectangle<int> ReverbEditorComponent::getPreferredBounds() const
{
    return { 0, 0, columns * cellWidth + 2 * padding,
             menuRowHeight + viewHeight + (int) sectionTitles.size() * (titleHeight + cellHeight) + 2 * padding };
}

void ReverbEditorComponent::resized()
{
    auto area = getLocalBounds().reduced(padding);
    auto menuRow = area.removeFromTop(menuRowHeight);

    modeMenu->setBounds(menuRow.removeFromLeft(menuRow.getWidth() / 2).reduced(2));
    tonalityMenu->setBounds(menuRow.reduced(2));

    view->setBounds(area.removeFromTop(viewHeight).withSizeKeepingCentre(viewWidth, viewHeight));

    const int sectionHeight = titleHeight + cellHeight;

    for (size_t section = 0; section < sectionTitles.size(); ++section)
        sectionTitles[section]->setBounds(area.getX(), area.getY() + (int) section * sectionHeight, area.getWidth(), titleHeight);

    const auto& knobConfig = ConfigFactory::getInstance().getKnobConfig(ConfigKeys::EffectFaceKnob);
    const int knobWidth = knobConfig.getFixedWidth().value_or(40);
    const int knobHeight = knobConfig.getFixedHeight().value_or(40);

    for (size_t index = 0; index < knobs.size(); ++index)
    {
        if (knobs[index] == nullptr)
            continue;

        const auto [section, column] = cellOf((int) index);
        auto cell = juce::Rectangle<int>(area.getX() + column * cellWidth, area.getY() + section * sectionHeight + titleHeight,
                                         cellWidth, cellHeight);
        labels[index]->setBounds(cell.removeFromBottom(labelHeight));
        knobs[index]->setBounds(cell.withSizeKeepingCentre(knobWidth, knobHeight));
    }
}
