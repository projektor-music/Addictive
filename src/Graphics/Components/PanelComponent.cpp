/*
  ==============================================================================

    PanelComponent.cpp
    Created: 26 Oct 2025 5:54:53pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "PanelComponent.h"

//==============================================================================
PanelComponent::PanelComponent()
{
    // In your constructor, you should add any child components, and
    // initialise any special settings that your component needs.

}
PanelComponent::PanelComponent(std::string headerText,
    bool isFloating,
    bool hasHeader,
    bool hasClose,
    bool hasMinimize,
    bool hasOutline,
    bool italic,
    int textHeight,
    int textOffset,
    ColourManager::Type background,
    ColourManager::Type outlineMain,
    ColourManager::Type outlineAccent,
    ColourManager::Type header,
    ColourManager::Type selected,
    ColourManager::Type backgroundHover)
    : headerText(headerText),
    isFloating(isFloating),
    hasHeader(hasHeader),
    hasClose(hasClose),
    hasMinimize(hasMinimize),
    hasOutline(hasOutline),
    italic(italic),
    textHeight(textHeight),
    textOffset(textOffset),
    background(background),
    outlineMain(outlineMain),
    outlineAccent(outlineAccent),
    header(header),
    selected(selected),
    backgroundHover(backgroundHover)
{
    if (hasClose) {
        closeButton = std::make_unique<ButtonComponent>(
            background, backgroundHover, selected,
            outlineMain, outlineAccent,
            outlineMain, outlineMain, "X", 2.0f, 4.0f
        );
        closeButton->addMouseListener(this, true);
        this->addChildComponent(closeButton.get());
        addAndMakeVisible(closeButton.get());
    }
    if (hasMinimize) {
        minimizeButton = std::make_unique<ButtonComponent>(
            background, backgroundHover, selected,
            outlineMain, outlineAccent,
            outlineMain, outlineMain, "-", 2.0f, 4.0f
        );
        minimizeButton->addMouseListener(this, true);
        this->addChildComponent(minimizeButton.get());
        addAndMakeVisible(minimizeButton.get());
    }
    if (!hasHeader) {
        lowerOffset = 0;
    }
}

PanelComponent::~PanelComponent()
{
}

// TODO: figure out a better text width in pixels solution. 
// TODO: floating dragbar doesn't render properly.
// TODO: implement close & minimize

void PanelComponent::paint (juce::Graphics& g)
{
    int width = getWidth();
    int headerHeight = textOffset + textHeight;
    int textLength = (int)(headerText.length());
    int textTotal = (textOffset + textLength);
    int lowerY = headerHeight + lowerOffset;
    int halfY = lowerY / 2;

    g.setOpacity(1);
    g.setColour(ColourManager::getInstance().get(background));

    g.fillRect(getLocalBounds());

    if (hasOutline) {
        g.setColour(ColourManager::getInstance().get(outlineMain));
        g.drawRect(getLocalBounds(), 1);
    }
    if (hasHeader)
        drawHeader(g, halfY, width, headerHeight, textLength);
}

void PanelComponent::resized()
{
    
    int headerHeight = textOffset + textHeight;
    int lowerY = headerHeight + lowerOffset;
    if (hasClose)
        closeButton.get()->setBounds(this->getWidth() - lowerY, 0, lowerY, lowerY);
    if (hasMinimize)
        minimizeButton.get()->setBounds(this->getWidth() - (lowerY * 2), 0, lowerY, lowerY);
    updateChildVisibility();
}

void PanelComponent::updateChildVisibility()
{
    int headerHeight = textOffset + textHeight;
    int lowerY = headerHeight + lowerOffset;
    for (auto* child : getChildren())
    {
        // Don't affect the close button or minimize button or any invisible elements
        if (child == closeButton.get() || child == minimizeButton.get() || !child->isVisible())
            continue;

        // If this child lies below the header area then toggle its visibility
        bool shouldBeVisible = !minimized && child->getY() >= lowerY;

        child->setVisible(shouldBeVisible);
        child->setInterceptsMouseClicks(shouldBeVisible, shouldBeVisible);
    }
}

void PanelComponent::close() 
{
    if (auto* parent = getParentComponent())
    {
        // Check if parent is the top-level plugin editor
        if (dynamic_cast<juce::AudioProcessorEditor*>(parent) != nullptr)
        {
            if (auto* window = findParentComponentOfClass<juce::DocumentWindow>())
            {
                window->closeButtonPressed(); 
            }
            else if (juce::JUCEApplicationBase::isStandaloneApp())
            {
                juce::JUCEApplicationBase::quit();
            }
            else
            {
                if (auto* editor = dynamic_cast<juce::AudioProcessorEditor*>(parent))
                    editor->getAudioProcessor()->editorBeingDeleted(editor);

                parent->removeChildComponent(this);
            }
        }
        else
        {
            // Remove and destroy this panel safely
            parent->removeChildComponent(this);
            delete this;
        }
    }
}

void PanelComponent::minimize() 
{
    int headerHeight = textOffset + textHeight;
    int lowerY = headerHeight + lowerOffset;
    if (minimized) {
        this->setSize(this->getWidth(), oldHeight);
        minimized = false;
    }
    else {
        oldHeight = this->getHeight();
        this->setSize(this->getWidth(), lowerY);
        minimized = true;
    }
    updateChildVisibility();
}

void PanelComponent::drawHeader(juce::Graphics& g, int halfY, int width, int headerHeight, int textLength)
{
    if (italic) {
        g.setFont(FontManager::getInstance().get(FontManager::Header_italic).withHeight(headerHeight).italicised());

    }
    else {
        g.setFont(FontManager::getInstance().get(FontManager::Header).withHeight(headerHeight));
    }
    float textWidth = g.getCurrentFont().getStringWidthFloat(headerText);
    int textTotal = textWidth + textOffset;
    int lowerY = headerHeight + lowerOffset;
    int barrierX = textTotal + 5;
    if (!hasOutline) {
        g.drawLine(0, 0, getWidth(), 0, 2);
    }
    g.drawLine(0, lowerY, getWidth(), lowerY, 2); // draw the lower line
    g.drawLine(barrierX, 0, barrierX, headerHeight + 2, 2); //Draw the barrier
    if (isFloating) 
    {
        drawHeaderBarsFloating(g, barrierX + 1, width, lowerY - 1);
    } 
    else {
        if (hasMinimize) {
            drawHeaderBars(g, barrierX + 1, 1, width - ((headerHeight + 2) * 2), lowerY - 1);
        }
        else {
            if (hasClose) {
                drawHeaderBars(g, barrierX + 1, 1, width - (headerHeight + 2), lowerY - 1);
            }
            else {
                drawHeaderBars(g, barrierX + 1, 1, width - 1, lowerY - 1);
            }
        }
    }

    g.setColour(ColourManager::getInstance().get(header));
    g.drawText(headerText, juce::Rectangle(textOffset, 0, textTotal + 2, textHeight),
        juce::Justification::topLeft, false);   
}

void PanelComponent::mouseUp(const juce::MouseEvent& event)
{
    if (event.eventComponent == closeButton.get())
        close();
    if (event.eventComponent == minimizeButton.get())
        minimize();
}

void PanelComponent::drawHeaderBars(juce::Graphics& g, int x, int y, int width, int height)
{
    const float lineThickness = 1.0f;
    juce::Colour highlight = ColourManager::getInstance().get(outlineAccent);

    // Create a gradient to add depth
    juce::ColourGradient grad(highlight.withAlpha(0.3f), x, y,
        highlight.withAlpha(0.05f), x, y + height, false);

    g.setGradientFill(grad);
    g.fillRect(x, y, width, height);

    // Overlay some subtle horizontal bars
    g.setColour(highlight.withAlpha(0.4f));

    for (int i = 0; i < 5; ++i)
    {
        float yOffset = y + (height / 6.0f) * (i + 1);
        float opacity = 0.25f + 0.15f * std::sin(i * 0.8f); // slight variation per line

        g.setOpacity(opacity);
        g.drawLine(x + 2.0f, yOffset, x + width - 2.0f, yOffset, lineThickness);
    }
    g.setOpacity(1.0f);

    // Optional subtle inner glow / edge strip
    g.setColour(highlight.withAlpha(0.15f));
    g.fillRect(juce::Rectangle<float>(x, y, 3.0f, height)); // left edge glow
    g.fillRect(juce::Rectangle<float>(x + width - 3.0f, y, 3.0f, height)); // right edge glow
}

void PanelComponent::drawHeaderBarsFloating(juce::Graphics& g, int x, int width, int height)
{
    for (int i = 1; i < height; i++)
    {
        if (i % 4 == 0) {
            if (hasMinimize)
            {
                g.drawLine(x, i, width - ((height + 2) * 2), i, 1); //Accent Line
            }
            else {
                if (hasClose)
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