/*
  ==============================================================================

    BoxSliderHorizontalComponent.cpp
    Created: 28 Jun 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "BoxSliderHorizontalComponent.h"

#include "Graphics/Configs/ConfigFactory.h"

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

BoxSliderHorizontalComponent::~BoxSliderHorizontalComponent()
{
}

void BoxSliderHorizontalComponent::mouseDown(const juce::MouseEvent& e)
{
    // Chain first: this reaches juce::Slider::mouseDown, which fires onDragStart and begins the
    // host's change gesture. Skipping it would also lose the base's press-state tracking.
    BaseInteractiveSliderComponent::mouseDown(e);
    lastDragPos = e.position;
    dragProportion = valueToProportionOfLength(getValue());
}

void BoxSliderHorizontalComponent::mouseDrag(const juce::MouseEvent& e)
{
    // The drag is driven here rather than by juce::Slider so the modifier can be read live on
    // every event: each delta is scaled by whatever sensitivity is in effect *now*, and the result
    // accumulated in proportion space, so toggling Ctrl mid-drag changes speed without a jump.
    // Sensitivity is pixels per full range, so multiplying it makes the drag slower, not faster.
    const int sensitivity = e.mods.isCtrlDown() ? config.getDragSensitivity() * 4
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

    g.fillAll (resolveColor(config.getBackgroundKey()));

    g.setColour (resolveColor(config.getOutlineKey()));
    g.drawRect (getLocalBounds(), 1);

    g.setColour (resolveColor(config.getValueDisplayKey()));

    juce::Rectangle bounds = getLocalBounds().reduced(1);
    g.fillRect(bounds.removeFromLeft(int(getWidth() * val)));
}
