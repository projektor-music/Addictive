/*
  ==============================================================================

    TextLabelStaticComponent.cpp
    Created: 28 Jun 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "TextLabelStaticComponent.h"

#include "Graphics/Configs/ConfigFactory.h"
#include "Graphics/Configs/Shared/StateColorConfig.h"

//==============================================================================

TextLabelStaticComponent::TextLabelStaticComponent(ConfigKeys::TextLabelStaticType key, juce::String text)
    : config(ConfigFactory::getInstance().getTextLabelStaticConfig(key)), text(std::move(text))
{
}

void TextLabelStaticComponent::setText(const juce::String& newText)
{
    text = newText;
    repaint();
}

void TextLabelStaticComponent::paint (juce::Graphics& g)
{
    g.setFont(getDrawnFont());
    const auto& textColor = ConfigFactory::getInstance().getStateColorConfig(config.getTextKey());
    g.setColour(ColorManager::getInstance().get(textColor.getBase()));
    // Wraps onto further lines before shrinking, so a long name keeps its font size.
    if (config.getMaxLines() > 1)
        g.drawFittedText(text, getContentBounds(), config.getJustification(), config.getMaxLines(), 1.0f);
    else
        g.drawText(text, getContentBounds(), config.getJustification(), false);
}

void TextLabelStaticComponent::resized()
{
}

juce::String TextLabelStaticComponent::getDrawnText() const
{
    return text;
}

juce::Font TextLabelStaticComponent::getDrawnFont() const
{
    auto font = FontManager::getInstance().get(config.getFont()).withHeight(resolveTextHeight(config.getTextHeight()));

    return config.isItalic() ? font.italicised() : font;
}

juce::Rectangle<int> TextLabelStaticComponent::getTextBox() const
{
    return getContentBounds();
}

juce::Rectangle<int> TextLabelStaticComponent::getOutlineBox() const
{
    return {};
}

float TextLabelStaticComponent::getOutlineThickness() const
{
    return 0.0f;
}

juce::Justification TextLabelStaticComponent::getTextJustification() const
{
    return config.getJustification();
}

int TextLabelStaticComponent::getTextMaxLines() const
{
    return config.getMaxLines();
}
