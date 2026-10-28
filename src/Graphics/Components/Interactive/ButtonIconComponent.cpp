/*
  ==============================================================================

    ButtonIconComponent.cpp
    Created: 1 Jul 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ButtonIconComponent.h"
#include "Graphics/Components/BoxPainter.h"
#include "Graphics/Navigation/NavigationAccessibility.h"

#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

ButtonIconComponent::ButtonIconComponent(ConfigKeys::ButtonIconType key, const juce::String& icon)
    : config(ConfigFactory::getInstance().getButtonIconConfig(key)), icon(icon)
{
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
    setInterceptsMouseClicks(true, false);
    setNavigationRole(Role::Leaf);
}

void ButtonIconComponent::paint (juce::Graphics& g)
{
    // Everything is drawn inside the border box rather than getLocalBounds(), so the margin band
    // stays empty. fillAll() specifically cannot be used here -- it would flood the margin too,
    // which is the one call that silently defeats the whole box model.
    const auto border = getBorderBounds();

    BoxPainter::paint(g, border.toFloat(), resolveColor(config.getBackgroundKey()),
                      resolveColor(config.getOutlineKey()), config.getOutlineWidth(), config.getOutlineRounding());

    g.setColour (resolveColor(config.getIconKey()));
    g.setFont(getDrawnFont());
    g.drawText (getDrawnText(), getTextBox(), getTextJustification(), true);
}

void ButtonIconComponent::resized()
{
}

void ButtonIconComponent::setToggleState(bool shouldBeOn, juce::NotificationType notification)
{
    if (toggledOn == shouldBeOn)
        return;

    toggledOn = shouldBeOn;
    repaint();

    if (notification != juce::dontSendNotification && onToggle)
        onToggle(toggledOn);
}

void ButtonIconComponent::clicked()
{
    if (! config.isLatching())
        return;

    setToggleState(! toggledOn, juce::sendNotification);
}

std::optional<StateColorConfig::State> ButtonIconComponent::currentState() const
{
    if (isPressed() || toggledOn)
        return StateColorConfig::State::Select;

    return BaseInteractiveComponent::currentState();
}

std::unique_ptr<juce::AccessibilityHandler> ButtonIconComponent::createAccessibilityHandler()
{
    if (config.isLatching())
        return std::make_unique<ButtonAccessibilityHandler>(*this, [this] { return getToggleState(); });

    return std::make_unique<ButtonAccessibilityHandler>(*this, std::function<bool()> {});
}

juce::String ButtonIconComponent::getDrawnText() const
{
    return icon;
}

juce::Font ButtonIconComponent::getDrawnFont() const
{
    return FontManager::getInstance().get(config.getFont()).withHeight(resolveTextHeight(config.getTextHeight()));
}

juce::Rectangle<int> ButtonIconComponent::getTextBox() const
{
    // The border box rather than the content box, because a glyph is centred on the whole button.
    return getBorderBounds();
}

juce::Rectangle<int> ButtonIconComponent::getOutlineBox() const
{
    return getBorderBounds();
}

float ButtonIconComponent::getOutlineThickness() const
{
    return config.getOutlineWidth();
}

juce::Justification ButtonIconComponent::getTextJustification() const
{
    return juce::Justification::centred;
}
