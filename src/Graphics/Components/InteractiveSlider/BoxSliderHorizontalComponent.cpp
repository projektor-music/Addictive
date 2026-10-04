/*
  ==============================================================================

    BoxSliderHorizontalComponent.cpp
    Created: 28 Jun 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "BoxSliderHorizontalComponent.h"

#include "Graphics/Navigation/NavigationStep.h"

#include "Graphics/Configs/ConfigFactory.h"
#include "Core/Util/Constants.h"

//==============================================================================

BoxSliderHorizontalComponent::BoxSliderHorizontalComponent(ConfigKeys::BoxSliderHorizontalType key)
    : config(ConfigFactory::getInstance().getBoxSliderHorizontalConfig(key))
{
    setSliderStyle(juce::Slider::LinearHorizontal);
    setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);

    // Drag relative to the current value at a fixed sensitivity, and free the modifier key
    // from JUCE's velocity-swap so it can be used for fine adjustment instead.
    setSliderSnapsToMousePosition(false);
    setVelocityBasedMode(false);
    setVelocityModeParameters(1.0, 1, 0.0, false);
}

void BoxSliderHorizontalComponent::mouseDown(const juce::MouseEvent& e)
{
    // Chain first: this reaches juce::Slider::mouseDown, which fires onDragStart and begins the
    // host's change gesture. Skipping it would also lose the base's press-state tracking.
    BaseInteractiveSliderComponent::mouseDown(e);
    lastDragPos = e.position;
    dragProportion = valueToProportionOfLength(getValue());
}

bool BoxSliderHorizontalComponent::adjust(const int dx, const int dy, const bool fine)
{
    const int steps = dx + dy;

    if (steps == 0)
        return false;

    if (onDragStart)
        onDragStart();

    if (getInterval() >= 1.0)
    {
        setValue(getValue() + steps * getInterval(), juce::sendNotificationSync);
    }
    else
    {
        const double proportion = juce::jlimit(0.0, 1.0, valueToProportionOfLength(getValue())
                                                          + steps * (double) NavigationStep::pixels(fine)
                                                                  / (double) config.getDragSensitivity());
        setValue(proportionOfLengthToValue(proportion), juce::sendNotificationSync);
    }

    if (onDragEnd)
        onDragEnd();

    repaint();
    return true;
}

void BoxSliderHorizontalComponent::mouseDrag(const juce::MouseEvent& e)
{
    // The drag is driven here rather than by juce::Slider so the modifier can be read live on
    // every event: each delta is scaled by whatever sensitivity is in effect *now*, and the result
    // accumulated in proportion space, so toggling Ctrl mid-drag changes speed without a jump.
    // Sensitivity is pixels per full range, so multiplying it makes the drag slower, not faster.
    const int sensitivity = e.mods.isCtrlDown() ? config.getDragSensitivity() * Constants::ctrlFineDragRatio
                                                : config.getDragSensitivity();

    // Dragging right increases the value.
    const float delta = e.position.x - lastDragPos.x;
    lastDragPos = e.position;

    dragProportion = juce::jlimit(0.0, 1.0, dragProportion + delta / (double) sensitivity);
    setValue(proportionOfLengthToValue(dragProportion), juce::sendNotificationSync);
    repaint();
}

void BoxSliderHorizontalComponent::paint (juce::Graphics& g)
{
    double val = (getValue() - getMinimum()) / (getMaximum() - getMinimum());
    val = juce::jlimit(0.0, 1.0, val);

    // fillRect(getBorderBounds()) rather than fillAll(): this slider can carry a margin, and
    // fillAll would paint straight over it. With no margin key the two are the same rectangle.
    const auto border = getBorderBounds();

    g.setColour (resolveColor(config.getBackgroundKey()));
    g.fillRect (border);

    // One value for both the stroke below and the fill's inset further down: the fill has to sit
    // inside the outline, so reading them from anywhere but the same field lets them disagree.
    const int outline = static_cast<int>(config.getOutlineWidth());

    g.setColour (resolveColor(config.getOutlineKey()));
    g.drawRect (border, outline);

    g.setColour (resolveColor(config.getValueDisplayKey()));

    // Proportion taken against the box actually being filled, not getWidth(). The two differ by
    // twice the outline even with no margin, and by the margin as well once one is authored --
    // reading getWidth() here would let the fill run past the value it represents.
    juce::Rectangle bounds = border.reduced(outline);
    g.fillRect(bounds.removeFromLeft(int(bounds.getWidth() * val)));
}
