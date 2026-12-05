/*
  ==============================================================================

    UnisonPopupComponent.cpp
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "UnisonPopupComponent.h"

#include <vector>

#include "Core/Parameters/MixConfigs.h"
#include "Core/Util/Constants.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

//==============================================================================

namespace
{
    /** One draggable row: what it says, which lane it edits and how it reads. */
    struct ValueRow
    {
        const char* name;
        int lane;
        float minimum, maximum;
        ParameterFormats::Unit unit;
        int decimals;
        bool wholeNumbers;
    };

    const std::array<ValueRow, 4> valueRows {
        ValueRow { "Count",  MixConfigs::unisonCountLane,  1.0f, (float) Constants::maxUnisonCount, ParameterFormats::Unit::Normalised, 0, true },
        ValueRow { "Detune", MixConfigs::unisonDetuneLane, 0.0f, MixConfigs::unisonDetuneMax,       ParameterFormats::Unit::Cents,      1, false },
        ValueRow { "Blend",  MixConfigs::unisonBlendLane,  0.0f, MixConfigs::unisonBlendMax,        ParameterFormats::Unit::Percent,    1, false },
        ValueRow { "Spread", MixConfigs::unisonSpreadLane, 0.0f, MixConfigs::unisonSpreadMax,       ParameterFormats::Unit::Percent,    1, false },
    };

    /** One menu row: what it says, which entry it edits and its options in enum order. */
    struct ChoiceRow
    {
        const char* name;
        const juce::String& id;
        std::vector<const char*> options;
    };

    const std::array<ChoiceRow, 2> choiceRows {
        ChoiceRow { "Spacing", MixConfigs::unisonSpacingID, { "Linear", "Exponential", "Inv. Exponential", "Random" } },
        ChoiceRow { "Style",   MixConfigs::unisonStyleID,   { "Standard", "Tight" } },
    };

    /** Where each row sits, top to bottom: an index into valueRows, or into choiceRows past them. */
    constexpr std::array<size_t, 6> displayOrder { 0, 1, 4, 2, 3, 5 };

    constexpr int watchRateDivisor = 4;
}

UnisonPopupComponent::UnisonPopupComponent(const MixMatrixConfig& configToUse, const int cellToEdit, DomainStateRegistry& domainStateToUse,
                                           DomainStateWatcher& watcherToUse)
    : PanelComponent(configToUse.getPopupPanelKey()), config(configToUse), domainState(domainStateToUse), watcher(watcherToUse),
      cell(cellToEdit)
{
    setNavigationLevel(true);
    setTitle("Unison");
    setWantsKeyboardFocus(true);
    ManualAnchor::set(*this, ManualAnchors::mixUnison);

    const auto handle = domainState.resolve(MixConfigs::unisonID);

    for (size_t index = 0; index < valueRows.size(); ++index)
    {
        const auto& row = valueRows[index];

        editables[index] = std::make_unique<DomainStateEditableParameter>(domainState, watcher, handle, cell, row.name,
                                                                          row.unit, row.decimals, row.lane);
        editables[index]->setDisplayRange({ row.minimum, row.maximum });
        editables[index]->setWholeNumbers(row.wholeNumbers);

        values[index] = std::make_unique<TextLabelDraggableComponent>(config.getPopupFieldKey(), *editables[index]);
        ManualAnchor::set(*values[index], ManualAnchors::mixUnison);
    }

    choiceMenu = std::make_unique<MenuListComponent>(ConfigFactory::getInstance().getMenuDropdownConfig(config.getModeMenuKey()));
    choiceMenu->onDismiss = [this] { choiceMenu->hide(); };

    for (size_t index = 0; index < choiceRows.size(); ++index)
    {
        choiceHandles[index] = domainState.resolve(choiceRows[index].id);

        choices[index] = std::make_unique<ButtonTextComponent>(config.getButtonKey(), "");
        choices[index]->onClick = [this, index] { openChoice(index); };
        ManualAnchor::set(*choices[index], ManualAnchors::mixUnison);

        watcher.watch(this, choiceHandles[index], watchRateDivisor, [this] { refreshChoices(); });
    }

    for (size_t position = 0; position < displayOrder.size(); ++position)
    {
        const size_t row = displayOrder[position];
        const bool isValue = row < valueRows.size();

        labels[position] = std::make_unique<TextLabelStaticComponent>(config.getPopupLabelKey(),
                                                                       isValue ? valueRows[row].name : choiceRows[row - valueRows.size()].name);
        controls[position] = isValue ? static_cast<juce::Component*>(values[row].get()) : choices[row - valueRows.size()].get();

        addAndMakeVisible(labels[position].get());
        addAndMakeVisible(controls[position]);
    }

    refreshChoices();
}

UnisonPopupComponent::~UnisonPopupComponent()
{
    watcher.unwatchAll(this);
}

void UnisonPopupComponent::refreshChoices()
{
    for (size_t index = 0; index < choiceRows.size(); ++index)
    {
        const auto& options = choiceRows[index].options;
        const int option = juce::jlimit(0, (int) options.size() - 1, (int) std::lround(domainState.get(choiceHandles[index], cell)));

        choices[index]->setLabel(options[(size_t) option]);
    }
}

void UnisonPopupComponent::openChoice(const size_t choice)
{
    const bool wasOpen = choiceMenu->isShowing() && openedChoice == choice;

    choiceMenu->hide();

    if (wasOpen)
        return;

    const auto& options = choiceRows[choice].options;
    std::vector<MenuNode> nodes;

    for (size_t option = 0; option < options.size(); ++option)
    {
        MenuNode node;
        node.label = options[option];
        node.id = juce::String((int) option);
        nodes.push_back(node);
    }

    choiceMenu->setNodes(nodes, [this, choice](const juce::String& id, bool)
    {
        choiceMenu->hide();
        domainState.set(choiceHandles[choice], cell, (float) id.getIntValue());
    });

    choiceMenu->setSelectedId(juce::String((int) std::lround(domainState.get(choiceHandles[choice], cell))));
    openedChoice = choice;
    choiceMenu->showFor(*choices[choice], choices[choice]->getLocalBounds());
}

bool UnisonPopupComponent::containsScreenPoint(const juce::Point<int> screenPoint) const
{
    return getScreenBounds().contains(screenPoint)
           || (choiceMenu->isShowing() && choiceMenu->getScreenBounds().contains(screenPoint));
}

void UnisonPopupComponent::resized()
{
    auto area = getLocalBounds().reduced(config.getPopupPadding());

    for (size_t position = 0; position < labels.size(); ++position)
    {
        auto row = area.removeFromTop(config.getPopupRowHeight());
        area.removeFromTop(config.getPopupRowGap());

        labels[position]->setBounds(row.removeFromLeft(config.getPopupLabelWidth()));
        row.removeFromLeft(config.getPopupLabelGap());
        controls[position]->setBounds(row);
    }
}

bool UnisonPopupComponent::keyPressed(const juce::KeyPress& key)
{
    if (key != juce::KeyPress::escapeKey || ! onDismiss)
        return false;

    onDismiss();
    return true;
}
