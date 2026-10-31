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

void PanelComponent::setHeaderTitle(const juce::String& title)
{
    if (header != nullptr)
        header->setTitle(title);
}

PresetBrowserComponent* PanelComponent::getPresetBrowser() const noexcept
{
    return header != nullptr ? header->getPresetBrowser() : nullptr;
}

void PanelComponent::setOpenManualHandler(std::function<void()> handler)
{
    if (header != nullptr)
        header->setOpenManualHandler(std::move(handler));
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
        const int width = getOutlineWidth();

        if (topOutlineDrawn)
        {
            g.drawRect(getLocalBounds(), width);
        }
        else
        {
            g.fillRect(0, 0, width, getHeight());
            g.fillRect(getWidth() - width, 0, width, getHeight());
            g.fillRect(0, getHeight() - width, getWidth(), width);
        }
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
        bool shouldBeVisible = (! minimized || child == keptChild.getComponent()) && child->getY() >= lowerY;
        child->setVisible(shouldBeVisible);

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

int PanelComponent::getEffectiveHeight(const int fullHeight) const
{
    return minimized ? minimizedHeight() : fullHeight;
}

void PanelComponent::setKeptWhenMinimized(juce::Component* child, const int height)
{
    keptChild = child;
    keptHeight = child != nullptr ? height : 0;
}

int PanelComponent::minimizedHeight() const
{
    return getContentTop() + (keptChild != nullptr ? keptHeight : 0);
}

void PanelComponent::minimize()
{
    if (minimized)
    {
        minimized = false;
    }
    else
    {
        // Captured rather than re-derived from the config, so a panel resized since it was built
        // returns to the size it actually had.
        oldHeight = getHeight();
        minimized = true;
    }

    const int height = minimized ? minimizedHeight() : oldHeight;

    // setSize() keeps the top-left corner, so it moves the BOTTOM edge -- the wrong end for a panel
    // pinned to the bottom of the window, whose header would float up to where its top used to be.
    if (config.minimizesToBottom())
        setBounds(getX(), getBottom() - height, getWidth(), height);
    else
        setSize(getWidth(), height);

    // Before the visibility pass, not after, because that owner's layout is authoritative for
    // position: it overwrites the bounds set above, and the pass below reads positions.
    if (onMinimizeChanged)
        onMinimizeChanged();

    // Force, so restoring from minimized re-shows content that the minimize step hid -- and LAST,
    // once the owner has moved its children back. A child whose Y is measured from this panel's
    // BOTTOM sits far above the top while the panel is collapsed, so a pass run before the owner's
    // layout reads every one of them as out of bounds and hides them permanently.
    updateChildVisibility(true);
}
