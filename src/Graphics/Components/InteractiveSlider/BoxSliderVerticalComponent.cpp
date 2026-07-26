/*
  ==============================================================================

    BoxSliderVerticalComponent.cpp
    Created: 1 Nov 2025 9:05:14pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "BoxSliderVerticalComponent.h"

#include "Graphics/Configs/ConfigFactory.h"
#include "Core/Util/Constants.h"

//==============================================================================

BoxSliderVerticalComponent::BoxSliderVerticalComponent(ConfigKeys::BoxSliderVerticalType key)
    : config(ConfigFactory::getInstance().getBoxSliderVerticalConfig(key))
{
    setSliderStyle(juce::Slider::LinearVertical);
    setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
    setRange(0.0, 1.0, 0.0000001);
    setSkewFactor(1.0);

    // Drag relative to the current value at a fixed sensitivity, and free the modifier key
    // from JUCE's velocity-swap so it can be used for fine adjustment instead.
    setSliderSnapsToMousePosition(false);
    setVelocityBasedMode(false);
    setVelocityModeParameters(1.0, 1, 0.0, false);
}

BoxSliderVerticalComponent::~BoxSliderVerticalComponent()
{
}

void BoxSliderVerticalComponent::mouseDown(const juce::MouseEvent& e)
{
    // Chain first: this reaches juce::Slider::mouseDown, which fires onDragStart and begins the
    // host's change gesture. Skipping it would also lose the base's press-state tracking.
    BaseInteractiveSliderComponent::mouseDown(e);
    lastDragPos = e.position;
    dragProportion = valueToProportionOfLength(getValue());
}

void BoxSliderVerticalComponent::mouseDrag(const juce::MouseEvent& e)
{
    // The drag is driven here rather than by juce::Slider so the modifier can be read live on
    // every event: each delta is scaled by whatever sensitivity is in effect *now*, and the result
    // accumulated in proportion space, so toggling Ctrl mid-drag changes speed without a jump.
    // Sensitivity is pixels per full range, so multiplying it makes the drag slower, not faster.
    const int sensitivity = e.mods.isCtrlDown() ? config.getDragSensitivity() * Constants::ctrlFineDragRatio
                                                : config.getDragSensitivity();

    // Dragging up increases the value.
    const float delta = lastDragPos.y - e.position.y;
    lastDragPos = e.position;

    dragProportion = juce::jlimit(0.0, 1.0, dragProportion + delta / (double) sensitivity);
    setValue(proportionOfLengthToValue(dragProportion), juce::sendNotificationSync);
    repaint();
}

void BoxSliderVerticalComponent::paint (juce::Graphics& g)
{
    double val = (getValue() - getMinimum()) / (getMaximum() - getMinimum());
    val = juce::jlimit(0.0, 1.0, val);

    g.fillAll (resolveColor(config.getBackgroundKey()));

    // One value for both the stroke below and the fill's inset further down: the fill has to sit
    // inside the outline, so reading them from anywhere but the same field lets them disagree.
    const int outline = static_cast<int>(config.getOutlineWidth());

    g.setColour (resolveColor(config.getOutlineKey()));
    g.drawRect (getLocalBounds(), outline);

    g.setColour (resolveColor(config.getValueDisplayKey()));

    juce::Rectangle bounds = getLocalBounds().reduced(outline);
    g.fillRect(bounds.removeFromBottom(int(getHeight() * val)));
}
