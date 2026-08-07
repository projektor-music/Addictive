/*
  ==============================================================================

    TextLabelDraggableComponent.cpp
    Created: 11 Jun 2026 10:12:39pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "TextLabelDraggableComponent.h"

#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

TextLabelDraggableComponent::TextLabelDraggableComponent(ConfigKeys::TextLabelDraggableType key, juce::RangedAudioParameter& parameter)
    : config(ConfigFactory::getInstance().getTextLabelDraggableConfig(key)), parameter(parameter)
{
    // The base fires onClick from its own final mouseUp, so this doubles as the gesture-end hook.
    // Note that it fires on EVERY mouse-up, including one with no drag in between -- which means
    // endChangeGesture() below can run without a matching beginChangeGesture(), and JUCE asserts on
    // that in debug builds.
    onClick = [this]
    {
        this->parameter.endChangeGesture();
        dragging = false;

        if (dragSource)
        {
            dragSource->enableUnboundedMouseMovement(false);
            dragSource.reset();
        }
    };
}

TextLabelDraggableComponent::~TextLabelDraggableComponent()
{
}

void TextLabelDraggableComponent::mouseDrag(const juce::MouseEvent& e)
{
    // Lazily start the gesture on the first drag event rather than on mouse-down, so a plain click
    // never opens one. Unbinding the mouse here is what lets a long drag keep going past the
    // label's edge or the edge of the screen.
    if (!dragging)
    {
        dragging = true;
        dragStartValue = parameter.getValue();
        parameter.beginChangeGesture();
        dragSource = e.source;
        dragSource->enableUnboundedMouseMovement(true);
    }

    // Read live rather than from e.mods, so pressing or releasing Ctrl part-way through a drag takes
    // effect immediately. Sensitivity is value-per-pixel, so dividing it slows the drag down.
    const bool ctrlDown = juce::ModifierKeys::getCurrentModifiersRealtime().isCtrlDown();
    const float sensitivity = ctrlDown ? config.getSensitivity() / static_cast<float>(Constants::ctrlFineDragRatio)
                                        : config.getSensitivity();

    // Screen Y grows downward, so this subtraction is what makes dragging up increase the value.
    // Measured against the mouse-down point rather than the previous event, so the value depends
    // only on where the pointer is now -- no accumulated drift, and no need to store a last
    // position.
    float dy = (float) (e.getMouseDownPosition().y - e.getPosition().y);
    float newValue = juce::jlimit(0.0f, 1.0f, dragStartValue + dy * sensitivity);
    parameter.setValueNotifyingHost(newValue);
    repaint();
}

void TextLabelDraggableComponent::mouseDoubleClick(const juce::MouseEvent&)
{
    parameter.beginChangeGesture();
    parameter.setValueNotifyingHost(parameter.getDefaultValue());
    parameter.endChangeGesture();
    repaint();
}

void TextLabelDraggableComponent::paint(juce::Graphics& g)
{
    // fillAll() specifically cannot be used here -- it would flood the margin band as well, which
    // is the one call that silently defeats the box model.
    const auto border = getBorderBounds();
    g.setColour(resolveColor(config.getBackgroundKey()));
    g.fillRect(border);

    auto font = FontManager::getInstance().get(config.getFont());
    g.setFont(font.withHeight(resolveTextHeight(config.getTextHeight())));

    // Converted out of normalised space for display: the parameter is stored 0..1, but the user
    // reads and reasons about the real quantity.
    g.setColour(resolveColor(config.getValueDisplayKey()));
    float actualValue = parameter.convertFrom0to1(parameter.getValue());
    g.drawText(juce::String(actualValue, config.getDecimalPlaces()), getContentBounds(), juce::Justification::centred);

    // drawRect contains its stroke inside the rectangle it is given, unlike drawRoundedRectangle,
    // so the outline sits wholly within the border box and none of it bleeds into the margin.
    g.setColour(resolveColor(config.getOutlineKey()));
    g.drawRect(border, static_cast<int>(config.getOutlineWidth()));
}

void TextLabelDraggableComponent::resized()
{
}
