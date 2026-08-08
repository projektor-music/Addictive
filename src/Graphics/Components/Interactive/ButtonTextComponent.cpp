/*
  ==============================================================================

    ButtonTextComponent.cpp
    Created: 26 Oct 2025 5:55:09pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ButtonTextComponent.h"

#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

ButtonTextComponent::ButtonTextComponent(ConfigKeys::ButtonTextType key, const std::string& label)
    : config(ConfigFactory::getInstance().getButtonTextConfig(key)), label(label)
{
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
    setInterceptsMouseClicks(true, false);
}

ButtonTextComponent::~ButtonTextComponent()
{
}

void ButtonTextComponent::paint (juce::Graphics& g)
{
    // Painted onto the border box rather than getLocalBounds(), and NOT with fillAll(): fillAll()
    // floods the whole component including any margin band, which is the one call that silently
    // defeats the box model. This button carries no margin today, so the two are the same rectangle
    // -- the point is that authoring one later cannot quietly break the paint.
    const auto border = getBorderBounds();

    g.setColour (resolveColor(config.getBackgroundKey()));
    g.fillRect (border);

    g.setColour (resolveColor(config.getOutlineKey()));
    g.drawRoundedRectangle(border.toFloat(), config.getOutlineRounding(), config.getOutlineWidth());

    g.setColour (resolveColor(config.getTextKey()));
    g.setFont(FontManager::getInstance().get(config.getFont()).withHeight(resolveTextHeight(config.getTextHeight())));
    g.drawText (label, getContentBounds(), juce::Justification::centred, true);
}

void ButtonTextComponent::resized()
{
}
