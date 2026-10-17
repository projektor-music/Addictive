/*
  ==============================================================================

    EqBandStripComponent.cpp
    Created: 17 Oct 2026 9:00:00am
    Author:  Projektor

  ==============================================================================
*/

#include "EqBandStripComponent.h"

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
    constexpr int menuRows = 4, knobRows = 3;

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

EqBandStripComponent::EqBandStripComponent(const int slotToUse, EffectUiContext& contextToUse)
    : slot(slotToUse),
      context(contextToUse)
{
    setNavigationRole(Role::Transparent);

    auto& apvts = context.parameters.getAudioProcessorValueTreeState();
    static const char* const knobNames[knobRows] { "Freq", "Gain", "Q" };

    for (int band = 0; band < EffectConfigs::eqBandCount; ++band)
    {
        auto& column = columns[(size_t) band];
        const auto lane = [this, band](const int laneIndex) { return juce::String(context.patch.getEqBand(slot, band, laneIndex)); };

        column.enabled = std::make_unique<ButtonTextComponent>(ConfigKeys::EffectFaceBypassButton, "Band " + std::to_string(band + 1));
        column.enabled->onToggle = [this, band](const bool on) { context.patch.setEqBand(slot, band, EffectConfigs::eqBandEnabledLane, on ? 1 : 0); };
        ManualAnchor::set(*column.enabled, ManualAnchors::eqBandEnabled);
        addAndMakeVisible(column.enabled.get());

        const auto makeMenu = [&](const std::vector<juce::String>& labels, const int laneIndex, const juce::String& anchor)
        {
            auto menu = std::make_unique<MenuDropdownComponent>(ConfigKeys::EffectsCanvasMenuDropdown, indexedNodes(labels), lane(laneIndex));
            menu->onSelect = [this, band, laneIndex](const juce::String& id) { context.patch.setEqBand(slot, band, laneIndex, id.getIntValue()); };
            ManualAnchor::set(*menu, anchor);
            addAndMakeVisible(menu.get());
            return menu;
        };

        column.type = makeMenu(EffectUi::eqBandTypeLabels(), EffectConfigs::eqBandTypeLane, ManualAnchors::eqBandType);
        column.slope = makeMenu(EffectUi::eqSlopeLabels(), EffectConfigs::eqBandSlopeLane, ManualAnchors::eqBandSlope);
        column.placement = makeMenu(EffectUi::eqPlacementLabels(), EffectConfigs::eqBandPlacementLane, ManualAnchors::eqBandPlacement);

        for (int row = 0; row < knobRows; ++row)
        {
            const int index = 3 * band + row;
            auto* parameter = apvts.getParameter(EffectParameterSpecs::parameterId(slot, index));

            if (parameter == nullptr)
                continue;

            auto knob = std::make_unique<KnobComponent>(ConfigKeys::EffectFaceKnob, *parameter, &context.tempo);

            if (context.modulation != nullptr)
                knob->wireModulation(*context.modulation, ModulationTargets::effectParamTarget(slot, index));

            ManualAnchor::set(*knob, EffectUi::manualAnchor(EffectType::Eq, index));
            addAndMakeVisible(knob.get());
            column.knobs[(size_t) row] = std::move(knob);

            column.labels[(size_t) row] = std::make_unique<TextLabelStaticComponent>(ConfigKeys::EffectFaceTextLabelStatic, knobNames[row]);
            addAndMakeVisible(column.labels[(size_t) row].get());
        }
    }

    refreshFromState();
    context.watcher.watch(this, context.domainState.resolve(EffectConfigs::eqBandID), watchDivisor, [this] { refreshFromState(); });
}

EqBandStripComponent::~EqBandStripComponent()
{
    context.watcher.unwatchAll(this);
}

void EqBandStripComponent::refreshFromState()
{
    for (int band = 0; band < EffectConfigs::eqBandCount; ++band)
    {
        auto& column = columns[(size_t) band];
        const int type = context.patch.getEqBand(slot, band, EffectConfigs::eqBandTypeLane);

        column.enabled->setToggleState(context.patch.getEqBand(slot, band, EffectConfigs::eqBandEnabledLane) != 0, juce::dontSendNotification);
        column.type->setSelectedId(juce::String(type));
        column.slope->setSelectedId(juce::String(context.patch.getEqBand(slot, band, EffectConfigs::eqBandSlopeLane)));
        column.placement->setSelectedId(juce::String(context.patch.getEqBand(slot, band, EffectConfigs::eqBandPlacementLane)));
        column.slope->setVisible(type == (int) EqBandType::LowCut || type == (int) EqBandType::HighCut);
    }
}

int EqBandStripComponent::getPreferredHeight() const
{
    return menuRows * menuRowHeight + knobRows * cellHeight;
}

void EqBandStripComponent::resized()
{
    const auto& knobConfig = ConfigFactory::getInstance().getKnobConfig(ConfigKeys::EffectFaceKnob);
    const int knobWidth = knobConfig.getFixedWidth().value_or(40);
    const int knobHeight = knobConfig.getFixedHeight().value_or(40);

    for (int band = 0; band < EffectConfigs::eqBandCount; ++band)
    {
        auto& column = columns[(size_t) band];
        auto area = juce::Rectangle<int>(band * columnWidth, 0, columnWidth, getHeight());

        column.enabled->setBounds(area.removeFromTop(menuRowHeight).reduced(2));
        column.type->setBounds(area.removeFromTop(menuRowHeight).reduced(2));
        column.slope->setBounds(area.removeFromTop(menuRowHeight).reduced(2));
        column.placement->setBounds(area.removeFromTop(menuRowHeight).reduced(2));

        for (size_t row = 0; row < column.knobs.size(); ++row)
        {
            auto cell = area.removeFromTop(cellHeight);

            if (column.knobs[row] == nullptr)
                continue;

            column.labels[row]->setBounds(cell.removeFromBottom(labelHeight));
            column.knobs[row]->setBounds(cell.withSizeKeepingCentre(knobWidth, knobHeight));
        }
    }
}
