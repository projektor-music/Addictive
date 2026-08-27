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

void ButtonTextComponent::setToggleState(bool shouldBeOn, juce::NotificationType notification)
{
    if (toggledOn == shouldBeOn)
        return;

    toggledOn = shouldBeOn;
    repaint();

    if (notification != juce::dontSendNotification && onToggle)
        onToggle(toggledOn);
}

bool ButtonTextComponent::getToggleState() const noexcept
{
    return toggledOn;
}

void ButtonTextComponent::clicked()
{
    setToggleState(! toggledOn, juce::sendNotification);
}

std::optional<StateColorConfig::State> ButtonTextComponent::currentState() const
{
    // The base first, never instead of: pressed and hover keep meaning exactly what they mean on
    // every other component in the family, and the latch only fills in what would have been rest.
    if (const auto interaction = BaseInteractiveComponent::currentState())
        return interaction;

    if (toggledOn)
        return StateColorConfig::State::Select;

    return std::nullopt;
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
