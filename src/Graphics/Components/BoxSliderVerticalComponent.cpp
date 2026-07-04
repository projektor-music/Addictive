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
#include "Graphics/Configs/Shared/StateColorConfig.h"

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
    juce::Slider::mouseDown(e);   // fires onDragStart / begins the drag gesture
    lastDragPos = e.position;
    dragProportion = valueToProportionOfLength(getValue());
}

void BoxSliderVerticalComponent::mouseDrag(const juce::MouseEvent& e)
{
    // Drive the drag ourselves so the modifier is read live every event: each mouse delta is
    // scaled by the sensitivity in effect *now*, accumulated in proportion space so toggling
    // Ctrl mid-drag changes speed seamlessly without a jump.
    const int sensitivity = e.mods.isCtrlDown() ? config.getDragSensitivity() * 4   // Ctrl → 1/4 responsiveness
                                                : config.getDragSensitivity();
    const float delta = lastDragPos.y - e.position.y;   // dragging up increases the value
    lastDragPos = e.position;

    dragProportion = juce::jlimit(0.0, 1.0, dragProportion + delta / (double) sensitivity);
    setValue(proportionOfLengthToValue(dragProportion), juce::sendNotificationSync);
    repaint();
}

void BoxSliderVerticalComponent::paint (juce::Graphics& g)
{
    double val = (getValue() - getMinimum()) / (getMaximum() - getMinimum());
    val = juce::jlimit(0.0, 1.0, val);

    const auto& background   = ConfigFactory::getInstance().getStateColorConfig(config.getBackgroundKey());
    const auto& outline      = ConfigFactory::getInstance().getStateColorConfig(config.getOutlineKey());
    const auto& valueDisplay = ConfigFactory::getInstance().getStateColorConfig(config.getValueDisplayKey());

    g.fillAll (ColorManager::getInstance().get(background.getBase()));   // clear the background

    g.setColour (ColorManager::getInstance().get(outline.getBase()));
    g.drawRect (getLocalBounds(), 1);   // draw an outline around the component

    g.setColour (ColorManager::getInstance().get(valueDisplay.getBase()));

    juce::Rectangle bounds = getLocalBounds().reduced(1);
    g.fillRect(bounds.removeFromBottom(int(getHeight() * val)));
}
