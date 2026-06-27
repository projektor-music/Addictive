/*
  ==============================================================================

    HeaderComponent.cpp
    Created: 27 Jun 2026 9:40:44am
    Author:  projektor-music

  ==============================================================================
*/

#include <JuceHeader.h>
#include "HeaderComponent.h"

//==============================================================================

HeaderComponent::HeaderComponent(const HeaderConfig& config, bool isFloating, bool hasOutline)
    : config(config), isFloating(isFloating), hasOutline(hasOutline)
{
    if (config.hasClose())
    {
        closeButton = std::make_unique<ButtonComponent>(
            config.getHeader(), config.getOutlineMain(), config.getOutlineAccent(),
            config.getOutlineMain(), config.getOutlineAccent(),
            config.getOutlineMain(), config.getOutlineMain(), "X", 2.0f, 4.0f);
        addAndMakeVisible(closeButton.get());
        closeButton->onClick = [this]() { if (onClose) onClose(); };
    }
    if (config.hasMinimize())
    {
        minimizeButton = std::make_unique<ButtonComponent>(
            config.getHeader(), config.getOutlineMain(), config.getOutlineAccent(),
            config.getOutlineMain(), config.getOutlineAccent(),
            config.getOutlineMain(), config.getOutlineMain(), "-", 2.0f, 4.0f);
        addAndMakeVisible(minimizeButton.get());
        minimizeButton->onClick = [this]() { if (onMinimize) onMinimize(); };
    }
}

HeaderComponent::~HeaderComponent()
{
}

int HeaderComponent::getHeaderHeight() const
{
    return config.getTextOffset() + config.getTextHeight() + lowerOffset;
}

void HeaderComponent::paint (juce::Graphics& g)
{
    if (config.isItalic()) {
        g.setFont(FontManager::getInstance().get(FontManager::Header_italic).withHeight(getHeaderHeight()).italicised());
    }
    else {
        g.setFont(FontManager::getInstance().get(FontManager::Header).withHeight(getHeaderHeight()));
    }
    float textWidth = juce::TextLayout::getStringWidth(g.getCurrentFont(), config.getName());
    int textTotal = textWidth + config.getTextOffset();
    int lowerY = getHeaderHeight() + lowerOffset;
    int barrierX = textTotal + 5;
    if (!hasOutline) {
        g.drawLine(0, 0, getWidth(), 0, 2);
    }
    g.drawLine(0, lowerY, getWidth(), lowerY, 2); // draw the lower line
    g.drawLine(barrierX, 0, barrierX, getHeaderHeight() + 2, 2); //Draw the barrier
    if (isFloating)
    {
        drawHeaderBarsFloating(g, barrierX + 1, getWidth(), lowerY - 1);
    }
    else {
        if (config.hasMinimize()) {
            drawHeaderBars(g, barrierX + 1, 1, getWidth() - ((getHeaderHeight() + 2) * 2), lowerY - 1);
        }
        else {
            if (config.hasClose()) {
                drawHeaderBars(g, barrierX + 1, 1, getWidth() - (getHeaderHeight() + 2), lowerY - 1);
            }
            else {
                drawHeaderBars(g, barrierX + 1, 1, getWidth() - 1, lowerY - 1);
            }
        }
    }

    g.setColour(ColorManager::getInstance().get(config.getHeader()));
    g.drawText(config.getName(), juce::Rectangle(config.getTextOffset(), 0, textTotal + 2, config.getTextHeight()),
        juce::Justification::topLeft, false);
}

void HeaderComponent::resized()
{
    int sz = getHeaderHeight();
    if (config.hasClose())
        closeButton->setBounds(getWidth() - sz, 0, sz, sz);
    if (config.hasMinimize())
        minimizeButton->setBounds(getWidth() - (config.hasClose() ? sz * 2 : sz), 0, sz, sz);
}

void HeaderComponent::drawHeaderBars(juce::Graphics& g, int x, int y, int width, int height)
{
    const float lineThickness = 1.0f;
    juce::Colour highlight = ColorManager::getInstance().get(config.getOutlineAccent());

    juce::ColourGradient grad(highlight.withAlpha(0.3f), x, y,
        highlight.withAlpha(0.05f), x, y + height, false);

    g.setGradientFill(grad);
    g.fillRect(x, y, width, height);

    g.setColour(highlight.withAlpha(0.4f));

    for (int i = 0; i < 5; ++i)
    {
        float yOffset = y + (height / 6.0f) * (i + 1);
        float opacity = 0.25f + 0.15f * std::sin(i * 0.8f);

        g.setOpacity(opacity);
        g.drawLine(x + 2.0f, yOffset, x + width - 2.0f, yOffset, lineThickness);
    }
    g.setOpacity(1.0f);

    g.setColour(highlight.withAlpha(0.15f));
    g.fillRect(juce::Rectangle<float>(x, y, 3.0f, height)); // left edge glow
    g.fillRect(juce::Rectangle<float>(x + width - 3.0f, y, 3.0f, height)); // right edge glow
}

void HeaderComponent::drawHeaderBarsFloating(juce::Graphics& g, int x, int width, int height)
{
    for (int i = 1; i < height; i++)
    {
        if (i % 4 == 0) {
            if (config.hasMinimize())
            {
                g.drawLine(x, i, width - ((height + 2) * 2), i, 1); //Accent Line
            }
            else {
                if (config.hasClose())
                {
                    g.drawLine(x, i, width - (height + 2), i, 1); //Accent Line
                }
                else {
                    g.drawLine(x, i, width - 1, i, 1); //Accent Line
                }
             }
        }
    }
}
