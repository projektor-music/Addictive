/*
  ==============================================================================

    TextLabelStaticComponent.cpp
    Created: 28 Jun 2026
    Author:  projektor-music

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

TextLabelStaticComponent::~TextLabelStaticComponent()
{
}

void TextLabelStaticComponent::setText(const juce::String& newText)
{
    text = newText;
    repaint();
}

void TextLabelStaticComponent::paint (juce::Graphics& g)
{
    auto font = FontManager::getInstance().get(config.getFont())
                    .withHeight(resolveTextHeight(config.getTextHeight()));
    if (config.isItalic())
        font = font.italicised();

    g.setFont(font);
    const auto& textColor = ConfigFactory::getInstance().getStateColorConfig(config.getTextKey());
    g.setColour(ColorManager::getInstance().get(textColor.getBase()));
    g.drawText(text, getContentBounds(), config.getJustification(), false);
}

void TextLabelStaticComponent::resized()
{
}
