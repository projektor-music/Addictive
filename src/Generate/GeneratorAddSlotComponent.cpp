/*
  ==============================================================================

    GeneratorAddSlotComponent.cpp
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "GeneratorAddSlotComponent.h"

#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

//==============================================================================

GeneratorAddSlotComponent::GeneratorAddSlotComponent(const ConfigKeys::GeneratorAddSlotType key)
    : config(ConfigFactory::getInstance().getGeneratorAddSlotConfig(key))
{
    ManualAnchor::set(*this, ManualAnchors::generatorAdd);
    setWantsKeyboardFocus(true);

    addButton = std::make_unique<ButtonTextComponent>(config.getButtonKey(), "+");
    overtoneRow = std::make_unique<ButtonTextComponent>(config.getButtonKey(), "Overtone");

    ManualAnchor::set(*addButton, ManualAnchors::generatorAdd);
    ManualAnchor::set(*overtoneRow, ManualAnchors::generatorAdd);

    addButton->onClick = [this] { setPicking(true); };

    overtoneRow->onClick = [this]
    {
        setPicking(false);

        if (onTypeChosen)
            onTypeChosen(GeneratorRoster::Type::Overtone);
    };

    addAndMakeVisible(addButton.get());
    addChildComponent(overtoneRow.get());
}

void GeneratorAddSlotComponent::resized()
{
    const auto content = getLocalBounds().reduced(config.getPadding());

    addButton->setBounds(content);
    overtoneRow->setBounds(content.withSizeKeepingCentre(content.getWidth(), config.getRowHeight()));
}

bool GeneratorAddSlotComponent::keyPressed(const juce::KeyPress& key)
{
    if (picking && key == juce::KeyPress::escapeKey)
    {
        setPicking(false);
        return true;
    }

    return false;
}

void GeneratorAddSlotComponent::setPicking(const bool shouldPick)
{
    picking = shouldPick;

    addButton->setVisible(! picking);
    overtoneRow->setVisible(picking);

    if (picking && isShowing())
        grabKeyboardFocus();
}
