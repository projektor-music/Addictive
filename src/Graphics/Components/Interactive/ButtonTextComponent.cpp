/*
  ==============================================================================

    ButtonTextComponent.cpp
    Created: 26 Oct 2025 5:55:09pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ButtonTextComponent.h"

#include "Core/Util/Constants.h"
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
    // Gated on the config, because latching used to happen on every click of every button. That
    // silently turned the four navigation tabs and the header's close/minimize buttons into
    // toggles: all four button configs declare a Select colour, so they latched visibly, and a tab
    // stayed highlighted after a second click that had not changed tabs.
    if (! config.isLatching())
        return;

    setToggleState(! toggledOn, juce::sendNotification);
}

std::optional<StateColorConfig::State> ButtonTextComponent::currentState() const
{
    // Written out rather than delegating to the base, because what this needs is the base's answer
    // MINUS its hover branch, and there is no way to ask for that. Both arms return the same state,
    // and they stay separate because they mean different things: one is a transient press, the other
    // is what the button is.
    if (isPressed())
        return StateColorConfig::State::Select;

    if (toggledOn)
        return StateColorConfig::State::Select;

    return std::nullopt;
}

juce::Colour ButtonTextComponent::hoverAdjusted(ConfigKeys::StateColorType key) const
{
    const auto colour = resolveColor(key);

    return isHovering() ? colour.darker(Constants::buttonHoverDim) : colour;
}

void ButtonTextComponent::paint (juce::Graphics& g)
{
    // Painted onto the border box rather than getLocalBounds(), and NOT with fillAll(): fillAll()
    // floods the whole component including any margin band, which is the one call that silently
    // defeats the box model. That mattered in the abstract until 2026-09-05, when the config gained
    // a margin key and the scale unit's toggle became the first button to author one -- the two
    // rectangles now genuinely differ, and this is why that took no change here.
    const auto border = getBorderBounds();

    g.setColour (hoverAdjusted(config.getBackgroundKey()));
    g.fillRect (border);

    g.setColour (hoverAdjusted(config.getOutlineKey()));
    g.drawRoundedRectangle(border.toFloat(), config.getOutlineRounding(), config.getOutlineWidth());

    g.setColour (hoverAdjusted(config.getTextKey()));
    g.setFont(FontManager::getInstance().get(config.getFont()).withHeight(resolveTextHeight(config.getTextHeight())));
    g.drawText (label, getContentBounds(), juce::Justification::centred, true);
}

void ButtonTextComponent::resized()
{
}
