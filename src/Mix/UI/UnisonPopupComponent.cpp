/*
  ==============================================================================

    UnisonPopupComponent.cpp
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "UnisonPopupComponent.h"

#include "Core/Parameters/MixConfigs.h"
#include "Core/Util/Constants.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

//==============================================================================

namespace
{
    /** One row: what it says, which lane it edits and how it reads. */
    struct Row
    {
        const char* name;
        int lane;
        float minimum, maximum;
        ParameterFormats::Unit unit;
        int decimals;
        bool wholeNumbers;
    };

    const std::array<Row, 4> rows {
        Row { "Count",  MixConfigs::unisonCountLane,  1.0f, (float) Constants::maxUnisonCount, ParameterFormats::Unit::Normalised, 0, true },
        Row { "Detune", MixConfigs::unisonDetuneLane, 0.0f, MixConfigs::unisonDetuneMax,       ParameterFormats::Unit::Cents,      1, false },
        Row { "Blend",  MixConfigs::unisonBlendLane,  0.0f, MixConfigs::unisonBlendMax,        ParameterFormats::Unit::Percent,    1, false },
        Row { "Spread", MixConfigs::unisonSpreadLane, 0.0f, MixConfigs::unisonSpreadMax,       ParameterFormats::Unit::Percent,    1, false },
    };
}

UnisonPopupComponent::UnisonPopupComponent(const MixMatrixConfig& configToUse, const int cell, DomainStateRegistry& domainState,
                                           DomainStateWatcher& watcher)
    : PanelComponent(configToUse.getPopupPanelKey()), config(configToUse)
{
    setNavigationLevel(true);
    setTitle("Unison");
    setWantsKeyboardFocus(true);
    ManualAnchor::set(*this, ManualAnchors::mixUnison);

    const auto handle = domainState.resolve(MixConfigs::unisonID);

    for (size_t index = 0; index < rows.size(); ++index)
    {
        const auto& row = rows[index];

        editables[index] = std::make_unique<DomainStateEditableParameter>(domainState, watcher, handle, cell, row.name,
                                                                          row.unit, row.decimals, row.lane);
        editables[index]->setDisplayRange({ row.minimum, row.maximum });
        editables[index]->setWholeNumbers(row.wholeNumbers);

        labels[index] = std::make_unique<TextLabelStaticComponent>(config.getPopupLabelKey(), row.name);
        values[index] = std::make_unique<TextLabelDraggableComponent>(config.getPopupFieldKey(), *editables[index]);

        ManualAnchor::set(*values[index], ManualAnchors::mixUnison);

        addAndMakeVisible(labels[index].get());
        addAndMakeVisible(values[index].get());
    }
}

void UnisonPopupComponent::resized()
{
    auto area = getLocalBounds().reduced(config.getPopupPadding());

    for (size_t index = 0; index < rows.size(); ++index)
    {
        auto row = area.removeFromTop(config.getPopupRowHeight());
        area.removeFromTop(config.getPopupRowGap());

        labels[index]->setBounds(row.removeFromLeft(config.getPopupLabelWidth()));
        row.removeFromLeft(config.getPopupLabelGap());
        values[index]->setBounds(row);
    }
}

bool UnisonPopupComponent::keyPressed(const juce::KeyPress& key)
{
    if (key != juce::KeyPress::escapeKey || ! onDismiss)
        return false;

    onDismiss();
    return true;
}
