/*
  ==============================================================================

    HorizontalBoxSliderComponent.cpp
    Created: 28 Jun 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "HorizontalBoxSliderComponent.h"

//==============================================================================

HorizontalBoxSliderComponent::HorizontalBoxSliderComponent(const HorizontalBoxSliderConfig& config)
    : config(config)
{
    setSliderStyle(juce::Slider::LinearHorizontal);
    setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);

    // Drag relative to the current value at a fixed sensitivity, and free the modifier key
    // from JUCE's velocity-swap so it can be used for fine adjustment instead.
    setSliderSnapsToMousePosition(false);
    setVelocityBasedMode(false);
    setVelocityModeParameters(1.0, 1, 0.0, false);
}

HorizontalBoxSliderComponent::~HorizontalBoxSliderComponent()
{
}

void HorizontalBoxSliderComponent::mouseDown(const juce::MouseEvent& e)
{
    juce::Slider::mouseDown(e);   // fires onDragStart / begins the drag gesture
    lastDragPos = e.position;
    dragProportion = valueToProportionOfLength(getValue());
}

void HorizontalBoxSliderComponent::mouseDrag(const juce::MouseEvent& e)
{
    // Drive the drag ourselves so the modifier is read live every event: each mouse delta is
    // scaled by the sensitivity in effect *now*, accumulated in proportion space so toggling
    // Ctrl mid-drag changes speed seamlessly without a jump.
    const int sensitivity = e.mods.isCtrlDown() ? config.getDragSensitivity() * 4   // Ctrl → 1/4 responsiveness
                                                : config.getDragSensitivity();
    const float delta = e.position.x - lastDragPos.x;   // dragging right increases the value
    lastDragPos = e.position;

    dragProportion = juce::jlimit(0.0, 1.0, dragProportion + delta / (double) sensitivity);
    setValue(proportionOfLengthToValue(dragProportion), juce::sendNotificationSync);
    repaint();
}

void HorizontalBoxSliderComponent::paint (juce::Graphics& g)
{
    double val = (getValue() - getMinimum()) / (getMaximum() - getMinimum());
    val = juce::jlimit(0.0, 1.0, val);

    g.fillAll (ColorManager::getInstance().get(config.getBackground()));   // clear the background

    g.setColour (ColorManager::getInstance().get(config.getOutline()));
    g.drawRect (getLocalBounds(), 1);   // draw an outline around the component

    g.setColour (ColorManager::getInstance().get(config.getValueDisplay()));

    juce::Rectangle bounds = getLocalBounds().reduced(1);
    g.fillRect(bounds.removeFromLeft(int(getWidth() * val)));
}
