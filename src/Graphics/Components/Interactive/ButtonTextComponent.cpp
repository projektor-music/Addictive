/*
  ==============================================================================

    ButtonTextComponent.cpp
    Created: 26 Oct 2025 5:55:09pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ButtonTextComponent.h"
#include "Graphics/Components/BoxPainter.h"
#include "Graphics/Navigation/NavigationAccessibility.h"

#include "Core/Util/Constants.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

namespace
{
    /** The modulation ring's stroke, drawn just inside the button's own outline. */
    constexpr float modulationOutlineWidth = 2.0f;
}

//==============================================================================

ButtonTextComponent::ButtonTextComponent(ConfigKeys::ButtonTextType key, const std::string& label)
    : config(ConfigFactory::getInstance().getButtonTextConfig(key)), label(label)
{
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
    setInterceptsMouseClicks(true, false);
    setNavigationRole(Role::Leaf);
    setTitle(juce::String(label));
}

void ButtonTextComponent::setLabel(const juce::String& newLabel)
{
    label = newLabel.toStdString();
    setTitle(newLabel);

    repaint();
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

void ButtonTextComponent::pressBegan(const juce::MouseEvent& e)
{
    modulationGestureActive = handleModulationMouseDown(e);
}

void ButtonTextComponent::mouseDrag(const juce::MouseEvent& e)
{
    handleModulationMouseDrag(e);
}

void ButtonTextComponent::clicked()
{
    // The flag is cleared here rather than in a mouseUp override, because the base's mouseUp is
    // final and this is the hook it calls -- so this is the one place a release reaches.
    const bool wasModulating = modulationGestureActive;

    modulationGestureActive = false;
    handleModulationMouseUp();

    // A release that ended a modulation gesture toggles nothing: assigning a modulator to a toggle
    // must not flip the toggle as a side effect, since the gesture edits the modulation rather than
    // the value.
    if (wasModulating)
        return;

    // Gated on the config, because latching used to happen on every click of every button. That
    // silently turned the four navigation tabs and the header's close/minimize buttons into
    // toggles: all four button configs declare a Select colour, so they latched visibly, and a tab
    // stayed highlighted after a second click that had not changed tabs.
    if (! config.isLatching())
        return;

    setToggleState(! toggledOn, juce::sendNotification);
}

void ButtonTextComponent::paintModulationOverlay(juce::Graphics& g, const juce::Colour accent, const juce::Colour marker,
                                                  float, float, const float liveNorm)
{
    // The boundary the router quantises a discrete target on, restated here because what this draws
    // is which side of it the modulation currently puts the value.
    constexpr float booleanBoundary = 0.5f;

    const auto border = getBorderBounds().toFloat();
    // Dimmed rather than hidden below the boundary, so the ring keeps saying "a modulator reaches this".
    const auto colour = liveNorm > booleanBoundary ? marker : accent.withAlpha(Modulatable::bandOpacity);

    g.setColour(colour);
    g.drawRoundedRectangle(border.reduced(config.getOutlineWidth()), config.getOutlineRounding(),
                           modulationOutlineWidth);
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

    BoxPainter::paint(g, border.toFloat(), hoverAdjusted(config.getBackgroundKey()),
                      hoverAdjusted(config.getOutlineKey()), config.getOutlineWidth(), config.getOutlineRounding());

    g.setColour (hoverAdjusted(config.getTextKey()));
    g.setFont(getDrawnFont());
    g.drawText (getDrawnText(), getTextBox(), getTextJustification(), true);

    // Last, so the modulation ring sits over the button's own outline rather than under it.
    paintModulation(g);
}

void ButtonTextComponent::resized()
{
}

std::unique_ptr<juce::AccessibilityHandler> ButtonTextComponent::createAccessibilityHandler()
{
    if (config.isLatching())
        return std::make_unique<ButtonAccessibilityHandler>(*this, [this] { return getToggleState(); });

    return std::make_unique<ButtonAccessibilityHandler>(*this, std::function<bool()> {});
}

juce::String ButtonTextComponent::getDrawnText() const
{
    return juce::String(label);
}

juce::Font ButtonTextComponent::getDrawnFont() const
{
    return FontManager::getInstance().get(config.getFont()).withHeight(resolveTextHeight(config.getTextHeight()));
}

juce::Rectangle<int> ButtonTextComponent::getTextBox() const
{
    return getContentBounds();
}

juce::Rectangle<int> ButtonTextComponent::getOutlineBox() const
{
    return getBorderBounds();
}

float ButtonTextComponent::getOutlineThickness() const
{
    return config.getOutlineWidth();
}

juce::Justification ButtonTextComponent::getTextJustification() const
{
    return juce::Justification::centred;
}
