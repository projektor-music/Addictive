/*
  ==============================================================================

    WheelComponent.cpp
    Created: 3 Oct 2026 2:16:09pm
    Author:  Projektor

  ==============================================================================
*/

#include "WheelComponent.h"

#include "Graphics/Navigation/NavigationStep.h"
#include "Graphics/Navigation/NavigationAccessibility.h"

#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

WheelComponent::WheelComponent(ConfigKeys::WheelType key, EditableParameter& parameter, bool springsBack)
    : config(ConfigFactory::getInstance().getWheelConfig(key)), parameter(parameter), springsBack(springsBack)
{
    // The thumb's hover colour needs a repaint on enter and exit.
    setRepaintsOnMouseActivity(true);

    shownValue = parameter.getValue();
    startTimer(pollIntervalMs);

    setNavigationRole(Role::Leaf);
}

void WheelComponent::paint(juce::Graphics& g)
{
    auto& factory = ConfigFactory::getInstance();
    const auto slot = getContentBounds().toFloat();
    const auto thumbHeight = (float) config.getThumbHeight();

    g.setColour(factory.getStateColorConfig(config.getTrackKey()).getColor(std::nullopt));
    g.fillRoundedRectangle(slot, config.getCornerRadius());

    // The thumb's centre runs from the slot's bottom at 0 to its top at 1, inset by half its height.
    const auto travel = juce::jmax(0.0f, slot.getHeight() - thumbHeight);
    const auto thumbTop = slot.getBottom() - thumbHeight - shownValue * travel;

    std::optional<StateColorConfig::State> thumbState;

    if (dragging)
        thumbState = StateColorConfig::State::Select;
    else if (isMouseOver())
        thumbState = StateColorConfig::State::Hover;

    g.setColour(factory.getStateColorConfig(config.getThumbKey()).getColor(thumbState));
    g.fillRoundedRectangle(slot.withY(thumbTop).withHeight(thumbHeight), config.getCornerRadius());

    g.setColour(factory.getStateColorConfig(config.getOutlineKey()).getColor(std::nullopt));
    g.drawRoundedRectangle(slot.reduced(config.getOutlineWidth() * 0.5f), config.getCornerRadius(),
                           config.getOutlineWidth());
}

void WheelComponent::mouseDown(const juce::MouseEvent&)
{
    parameter.beginChangeGesture();
    dragStartValue = parameter.getValue();
    dragging = true;
    repaint();
}

void WheelComponent::mouseDrag(const juce::MouseEvent& event)
{
    const auto travel = juce::jmax(1.0f, (float) (getContentBounds().getHeight() - config.getThumbHeight()));
    parameter.setValueNotifyingHost(
        juce::jlimit(0.0f, 1.0f, dragStartValue - (float) event.getDistanceFromDragStartY() / travel));
}

void WheelComponent::mouseUp(const juce::MouseEvent&)
{
    if (springsBack)
        parameter.setValueNotifyingHost(parameter.getDefaultValue());

    parameter.endChangeGesture();
    dragging = false;
    repaint();
}

bool WheelComponent::adjust(const int dx, const int dy, const bool fine)
{
    const int steps = dx + dy;

    if (steps == 0)
        return false;

    // Open until adjust mode ends, the key counterpart of a held drag, so a spring-back wheel stays bent.
    if (! dragging)
    {
        dragging = true;
        parameter.beginChangeGesture();
    }

    const auto travel = juce::jmax(1.0f, (float) (getContentBounds().getHeight() - config.getThumbHeight()));
    parameter.setValueNotifyingHost(
        juce::jlimit(0.0f, 1.0f, parameter.getValue() + (float) steps * NavigationStep::pixels(fine) / travel));
    return true;
}

void WheelComponent::navigationAdjustEnded()
{
    if (! dragging)
        return;

    if (springsBack)
        parameter.setValueNotifyingHost(parameter.getDefaultValue());

    parameter.endChangeGesture();
    dragging = false;
    repaint();
}

void WheelComponent::mouseDoubleClick(const juce::MouseEvent&)
{
    parameter.beginChangeGesture();
    parameter.setValueNotifyingHost(parameter.getDefaultValue());
    parameter.endChangeGesture();
}

void WheelComponent::timerCallback()
{
    if (const auto value = parameter.getValue(); value != shownValue)
    {
        shownValue = value;
        repaint();
    }
}

std::unique_ptr<juce::AccessibilityHandler> WheelComponent::createAccessibilityHandler()
{
    return std::make_unique<ParameterAccessibilityHandler>(*this, parameter);
}
