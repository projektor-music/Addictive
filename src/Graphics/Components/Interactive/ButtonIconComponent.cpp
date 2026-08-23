/*
  ==============================================================================

    ButtonIconComponent.cpp
    Created: 1 Jul 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ButtonIconComponent.h"

#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

ButtonIconComponent::ButtonIconComponent(ConfigKeys::ButtonIconType key, const juce::String& icon)
    : config(ConfigFactory::getInstance().getButtonIconConfig(key)), icon(icon)
{
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
    setInterceptsMouseClicks(true, false);
}

void ButtonIconComponent::setIcon(const juce::String& newIcon)
{
    icon = newIcon;
    repaint();
}

void ButtonIconComponent::paint (juce::Graphics& g)
{
    // Everything is drawn inside the border box rather than getLocalBounds(), so the margin band
    // stays empty. fillAll() specifically cannot be used here -- it would flood the margin too,
    // which is the one call that silently defeats the whole box model.
    const auto border = getBorderBounds();

    g.setColour (resolveColor(config.getBackgroundKey()));
    g.fillRect (border);

    g.setColour (resolveColor(config.getOutlineKey()));
    g.drawRoundedRectangle(border.toFloat(), config.getOutlineRounding(), config.getOutlineWidth());

    g.setColour (resolveColor(config.getIconKey()));
    g.setFont(FontManager::getInstance().get(config.getFont()).withHeight(resolveTextHeight(config.getTextHeight())));
    g.drawText (icon, border,
                juce::Justification::centred, true);
}

void ButtonIconComponent::resized()
{
}
