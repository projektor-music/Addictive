/*
  ==============================================================================

    OsWindowComponent.cpp
    Created: 2 Oct 2026 9:18:09pm
    Author:  Projektor

  ==============================================================================
*/

#include "OsWindowComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Graphics/Configs/Components/FloatingWindowConfig.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Graphics/Components/Window/TitleBarAccessoryProvider.h"
#include "Graphics/Units/WindowMenuComponent.h"

//==============================================================================

/** The strip and the content below it; the window's content component. */
class OsWindowComponent::Frame final : public juce::Component
{
public:
    /** Owns `content`; the strip is the floating header's height, from `config`'s panel. */
    Frame(const FloatingWindowConfig& frameConfig, std::unique_ptr<juce::Component> contentToHost)
        : config(frameConfig),
          stripHeight(ConfigFactory::getInstance().getHeaderConfig(
              ConfigFactory::getInstance().getPanelConfig(frameConfig.getPanelKey()).getHeaderKey()).getHeight()),
          content(std::move(contentToHost))
    {
        menu = std::make_unique<WindowMenuComponent>(config.getMenuButtonKey(), config.getMenuKey());
        addAndMakeVisible(menu.get());

        if (content != nullptr)
            addAndMakeVisible(content.get());

        if (auto* provider = dynamic_cast<TitleBarAccessoryProvider*>(content.get()))
        {
            accessory = provider->getTitleBarAccessory();
            accessoryWidth = provider->getTitleBarAccessoryWidth();

            if (accessory != nullptr)
                addAndMakeVisible(accessory);
        }
    }

    void paint(juce::Graphics& g) override
    {
        const auto& strip = ConfigFactory::getInstance().getStateColorConfig(config.getDetachedStripKey());
        g.setColour(ColorManager::getInstance().get(strip.getBase()));
        g.fillRect(getLocalBounds().removeFromTop(stripHeight));
    }

    void resized() override
    {
        auto bounds = getLocalBounds();
        auto strip = bounds.removeFromTop(stripHeight);
        if (menu != nullptr)
            menu->setBounds(strip.removeFromRight(stripHeight));

        if (accessory != nullptr)
            accessory->setBounds(strip.removeFromRight(accessoryWidth));

        if (content != nullptr)
            content->setBounds(bounds);
    }

    const FloatingWindowConfig& config;
    const int stripHeight;
    std::unique_ptr<juce::Component> content;
    std::unique_ptr<WindowMenuComponent> menu;

    // Owned by the content, which puts it in this strip.
    juce::Component* accessory = nullptr;
    int accessoryWidth = 0;
};

//==============================================================================

OsWindowComponent::OsWindowComponent(const ConfigKeys::FloatingWindowType key, const juce::String& title,
                                     std::unique_ptr<juce::Component> content)
    : juce::DocumentWindow(title, ColorManager::getInstance().get(ColorManager::Background_1),
                           juce::DocumentWindow::closeButton | juce::DocumentWindow::minimiseButton)
{
    const auto contentSize = content != nullptr ? content->getBounds() : juce::Rectangle<int>();

    frame = std::make_unique<Frame>(ConfigFactory::getInstance().getFloatingWindowConfig(key), std::move(content));

    // A copy, so a handler that destroys this window does not destroy the function it is running.
    const auto attach = [this] { if (const auto handler = onAttachRequested) handler(); };
    auto* provider = dynamic_cast<TitleBarAccessoryProvider*>(frame->content.get());

    if (provider != nullptr && provider->adoptWindowAction("Attach", attach))
    {
        frame->removeChildComponent(frame->menu.get());
        frame->menu.reset();
    }
    else
    {
        frame->menu->setEntries({ { "Attach", "attach", {} } }, [attach](const juce::String&) { attach(); });
    }

    frame->setSize(contentSize.getWidth(), contentSize.getHeight() + frame->stripHeight);

    setUsingNativeTitleBar(true);
    setContentNonOwned(frame.get(), true);
    setResizable(true, false);
    centreWithSize(getWidth(), getHeight());
    setVisible(true);
}

OsWindowComponent::~OsWindowComponent()
{
    // Cleared before the frame it points at is destroyed.
    clearContentComponent();
}

void OsWindowComponent::closeButtonPressed()
{
    // A copy, so a handler that destroys this window does not destroy the function it is running.
    const auto handler = onCloseRequested;

    if (handler)
        handler();
}

juce::Component* OsWindowComponent::getContent() const noexcept
{
    return frame != nullptr ? frame->content.get() : nullptr;
}

std::unique_ptr<juce::Component> OsWindowComponent::releaseContent()
{
    if (frame == nullptr || frame->content == nullptr)
        return {};

    if (auto* provider = dynamic_cast<TitleBarAccessoryProvider*>(frame->content.get()))
        provider->adoptWindowAction({}, nullptr);

    if (frame->accessory != nullptr)
        frame->removeChildComponent(frame->accessory);

    frame->accessory = nullptr;
    frame->accessoryWidth = 0;

    frame->removeChildComponent(frame->content.get());
    return std::move(frame->content);
}
