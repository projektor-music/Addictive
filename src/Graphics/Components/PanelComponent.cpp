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

PanelComponent::PanelComponent(const PanelConfig& config)
    : config(config)
{
    if (config.hasHeader()) {
        if (config.getHeaderConfig().hasClose()) {
            closeButton = std::make_unique<ButtonComponent>(
                config.getBackground(), config.getBackgroundHover(), config.getSelected(),
                config.getOutlineMain(), config.getOutlineAccent(),
                config.getOutlineMain(), config.getOutlineMain(), "X", 2.0f, 4.0f
            );
            closeButton->addMouseListener(this, true);
            this->addChildComponent(closeButton.get());
            addAndMakeVisible(closeButton.get());
        }
        if (config.getHeaderConfig().hasMinimize()) {
            minimizeButton = std::make_unique<ButtonComponent>(
                config.getBackground(), config.getBackgroundHover(), config.getSelected(),
                config.getOutlineMain(), config.getOutlineAccent(),
                config.getOutlineMain(), config.getOutlineMain(), "-", 2.0f, 4.0f
            );
            minimizeButton->addMouseListener(this, true);
            this->addChildComponent(minimizeButton.get());
            addAndMakeVisible(minimizeButton.get());
        }
    }
    else {
        lowerOffset = 0;
    }
}

PanelComponent::~PanelComponent()
{
}

void PanelComponent::paint (juce::Graphics& g)
{
    g.setOpacity(1);
    g.setColour(ColorManager::getInstance().get(config.getBackground()));
    g.fillRect(getLocalBounds());

    if (config.hasOutline()) {
        g.setColour(ColorManager::getInstance().get(config.getOutlineMain()));
        g.drawRect(getLocalBounds(), 1);
    }
}

void PanelComponent::resized()
{
    int headerHeight = config.hasHeader()
        ? config.getHeaderConfig().getTextOffset() + config.getHeaderConfig().getTextHeight()
        : 0;
    int lowerY = headerHeight + lowerOffset;
    if (config.hasHeader()) {
        if (config.getHeaderConfig().hasClose())
            closeButton->setBounds(getWidth() - lowerY, 0, lowerY, lowerY);
        if (config.getHeaderConfig().hasMinimize())
            minimizeButton->setBounds(getWidth() - (lowerY * 2), 0, lowerY, lowerY);
    }
    updateChildVisibility();
}

void PanelComponent::updateChildVisibility()
{
    int headerHeight = config.hasHeader()
        ? config.getHeaderConfig().getTextOffset() + config.getHeaderConfig().getTextHeight()
        : 0;
    int lowerY = headerHeight + lowerOffset;
    for (auto* child : getChildren())
    {
        if (child == closeButton.get() || child == minimizeButton.get() || !child->isVisible())
            continue;

        bool shouldBeVisible = !minimized && child->getY() >= lowerY;
        child->setVisible(shouldBeVisible);
        child->setInterceptsMouseClicks(shouldBeVisible, shouldBeVisible);
    }
}

void PanelComponent::close()
{
    if (auto* parent = getParentComponent())
    {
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
            parent->removeChildComponent(this);
            delete this;
        }
    }
}

void PanelComponent::minimize()
{
    int headerHeight = config.hasHeader()
        ? config.getHeaderConfig().getTextOffset() + config.getHeaderConfig().getTextHeight()
        : 0;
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

void PanelComponent::mouseUp(const juce::MouseEvent& event)
{
    if (event.eventComponent == closeButton.get())
        close();
    if (event.eventComponent == minimizeButton.get())
        minimize();
}
