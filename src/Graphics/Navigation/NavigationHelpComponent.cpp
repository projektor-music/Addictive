/*
  ==============================================================================

    NavigationHelpComponent.cpp
    Created: 4 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#include "NavigationHelpComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"

//==============================================================================

NavigationHelpComponent::NavigationHelpComponent()
{
    setSize(2 * padding + keysColumnWidth + actionColumnWidth, 2 * padding + (int) rows.size() * rowHeight);
}

void NavigationHelpComponent::paint(juce::Graphics& g)
{
    auto& colors = ColorManager::getInstance();

    g.fillAll(colors.get(ColorManager::Background_popup));
    g.setFont(FontManager::getInstance().get(FontManager::Main).withHeight(textHeight));

    auto area = getLocalBounds().reduced(padding);

    for (const auto& row : rows)
    {
        auto line = area.removeFromTop(rowHeight);

        g.setColour(colors.get(ColorManager::Text_main));
        g.drawText(row.keys, line.removeFromLeft(keysColumnWidth), juce::Justification::centredLeft, true);

        g.setColour(colors.get(ColorManager::Text_alt));
        g.drawText(row.action, line, juce::Justification::centredLeft, true);
    }
}
