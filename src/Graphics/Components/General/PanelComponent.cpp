/*
  ==============================================================================

    PanelComponent.cpp
    Created: 26 Oct 2025 5:54:53pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "PanelComponent.h"

#include "Graphics/Configs/ConfigFactory.h"
#include "Graphics/Configs/Shared/StateColorConfig.h"

//==============================================================================

PanelComponent::PanelComponent(ConfigKeys::PanelType key)
    : config(ConfigFactory::getInstance().getPanelConfig(key))
{
    if (config.hasHeader()) {
        header = std::make_unique<HeaderComponent>(config.getHeaderKey());
        // The header only creates (and fires) a button it actually has, so wiring both
        // callbacks unconditionally is harmless and keeps the panel from needing the header config.
        header->onClose = [this]{ close(); };
        header->onMinimize = [this]{ minimize(); };
        // Panel owns these states; push the initial values onto the header.
        header->setFloating(floating);
        addAndMakeVisible(header.get());
    }
}

PanelComponent::~PanelComponent()
{
}

void PanelComponent::paint (juce::Graphics& g)
{
    g.setOpacity(1);
    const auto& background = ConfigFactory::getInstance().getStateColorConfig(config.getBackgroundKey());
    g.setColour(ColorManager::getInstance().get(background.getBase()));
    g.fillRect(getLocalBounds());

    const auto& outlineMain = ConfigFactory::getInstance().getStateColorConfig(config.getOutlineMainKey());
    if (outlineMain.getBase() != ColorManager::Transparent) {
        g.setColour(ColorManager::getInstance().get(outlineMain.getBase()));
        g.drawRect(getLocalBounds(), static_cast<int>(config.getOutlineWidth()));
    }
}

int PanelComponent::headerStripHeight() const
{
    if (!config.hasHeader())
        return 0;
    const auto& headerConfig = ConfigFactory::getInstance().getHeaderConfig(config.getHeaderKey());
    return headerConfig.getHeight();
}

void PanelComponent::resized()
{
    int headerHeight = headerStripHeight();
    if (config.hasHeader()) {
        header->setBounds(0, 0, getWidth(), headerHeight);
    }
    updateChildVisibility();
}

int PanelComponent::getContentTop() const
{
    if (!config.hasHeader())
        return 0;

    // The padding's top edge, already scaled by the global step, taken as the distance between the
    // two box accessors rather than by resolving the key again -- BaseComponent owns that
    // arithmetic and resolveEdges() is private to it. Subtracting the border box's own Y keeps this
    // correct if a panel ever gains a margin as well.
    const int paddingTop = getContentBounds().getY() - getBorderBounds().getY();

    return headerStripHeight() + paddingTop;
}

void PanelComponent::updateChildVisibility(bool force)
{
    int lowerY = getContentTop();
    for (auto* child : getChildren())
    {
        // Skip the header: it sits above the threshold by definition, so the rule below would
        // hide it every pass. It manages its own visibility.
        if (child == header.get())
            continue;

        bool selfHidden = childrenHiddenBySelf.count(child) > 0;
        // Unless forced, don't resurrect children hidden elsewhere (e.g. inactive tabs) —
        // but a child this panel hid itself is always re-evaluated, so a transient
        // starvation doesn't hide it forever.
        if (!force && !child->isVisible() && !selfHidden)
            continue;

        // Update child visibility based on if the bounds fall within the header height.
        bool shouldBeVisible = !minimized && child->getY() >= lowerY;
        child->setVisible(shouldBeVisible);
        child->setInterceptsMouseClicks(shouldBeVisible, shouldBeVisible);

        if (shouldBeVisible)
            childrenHiddenBySelf.erase(child);
        else
            childrenHiddenBySelf.insert(child);
    }
}

void PanelComponent::close()
{
    if (auto* parent = getParentComponent())
    {
        if (dynamic_cast<juce::AudioProcessorEditor*>(parent) != nullptr)
        {
            //First check if the window is the outermost window & close the application if so.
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
            //Remove children before deleting.
            parent->removeChildComponent(this);
            delete this;
        }
    }
}

void PanelComponent::setFloating(bool shouldFloat)
{
    floating = shouldFloat;
    if (header)
        header->setFloating(floating);
}

void PanelComponent::minimize()
{
    // Find the header display (Needs attention: This function will only be called when a header is there, as the
    // minimize button is on the header, but it currently handles a state with no header, same with Resized())
    const int lowerY = getContentTop();
    if (minimized) {
        // Set the size back to the old height
        this->setSize(this->getWidth(), oldHeight);
        minimized = false;
    }
    else {
        // Save the old height & calculate the new height based on the height of the header, as that is the only
        // part we wish to display when a panel is minimized.
        oldHeight = this->getHeight();
        this->setSize(this->getWidth(), lowerY);
        minimized = true;
    }
    // run through the child components to decide which elements should be displayed (only header).
    // Force, so restoring from minimized re-shows content that the minimize step hid.
    updateChildVisibility(true);
}
