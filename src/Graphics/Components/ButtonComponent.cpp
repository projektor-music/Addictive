/*
  ==============================================================================

    ButtonComponent.cpp
    Created: 26 Oct 2025 5:55:09pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ButtonComponent.h"

//==============================================================================

ButtonComponent::ButtonComponent()
{
}

// TODO: implement or remove rounding
ButtonComponent::ButtonComponent(const ColorManager::Type background,
    const ColorManager::Type backgroundHover,
    const ColorManager::Type backgroundClicked,
    const ColorManager::Type outline,
    const ColorManager::Type outlineHover,
    const ColorManager::Type outlineClicked,
    const ColorManager::Type text,
    const std::string& label,
    float outlineWidth,
    float outlineRounding)
    : background(background),
    backgroundHover(backgroundHover),
    backgroundClicked(backgroundClicked),
    outline(outline),
    outlineHover(outlineHover),
    outlineClicked(outlineClicked),
    text(text),
    label(label),
    outlineWidth(outlineWidth),
    outlineRounding(outlineRounding)
{
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
    setInterceptsMouseClicks(true, false);
    currentBackground = ColorManager::getInstance().get(background);
    currentOutline = ColorManager::getInstance().get(outline);
    hovering = false;
}
ButtonComponent::~ButtonComponent()
{

}


void ButtonComponent::mouseDown(const juce::MouseEvent& event)
{
    this->currentBackground = ColorManager::getInstance().get(this->backgroundClicked);
    this->currentOutline = ColorManager::getInstance().get(this->outlineClicked);
    repaint();
}

void ButtonComponent::mouseUp(const juce::MouseEvent& event)
{
    if (hovering) {
        this->currentBackground = ColorManager::getInstance().get(this->backgroundHover);
        this->currentOutline = ColorManager::getInstance().get(this->outlineHover);
    }
    else {
        this->currentBackground = ColorManager::getInstance().get(this->background);
        this->currentOutline = ColorManager::getInstance().get(this->outline);
    }
    if (onClick)
        onClick();
    repaint();
}

void ButtonComponent::mouseEnter(const juce::MouseEvent& event)
{
    hovering = true;
    this->currentBackground = ColorManager::getInstance().get(this->backgroundHover);
    this->currentOutline = ColorManager::getInstance().get(this->outlineHover);
    repaint();
}

void ButtonComponent::mouseExit(const juce::MouseEvent& event)
{
    false;
    this->currentBackground = ColorManager::getInstance().get(this->background);
    this->currentOutline = ColorManager::getInstance().get(this->outline);
    repaint();
}

void ButtonComponent::paint (juce::Graphics& g)
{

    g.fillAll (currentBackground);   // clear the background

    g.setColour (currentOutline);
    g.drawRoundedRectangle(getLocalBounds().toFloat(), outlineRounding, outlineWidth);   // draw an outline around the component

    g.setColour (ColorManager::getInstance().get(this->text));
    g.setFont(FontManager::getInstance().get(FontManager::Small).withHeight(14.0f));
    g.drawText (label, getLocalBounds(),
                juce::Justification::centred, true);   // draw some placeholder text
}

void ButtonComponent::resized()
{
    // This method is where you should set the bounds of any child
    // components that your component contains..

}

ColorManager::Type ButtonComponent::getText()
{
    return this->text;
}

void ButtonComponent::setText(ColorManager::Type text)
{
    this->text = text;
}
