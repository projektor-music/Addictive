/*
  ==============================================================================

    FloatingWindowComponent.cpp
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "FloatingWindowComponent.h"

#include "Graphics/Configs/ConfigFactory.h"
#include "Graphics/Components/Window/TitleBarAccessoryProvider.h"
#include "Manual/ManualAnchor.h"

//==============================================================================

// The base class is constructed before any member of this one, so the panel key has to come from its
// own factory lookup rather than from `config` -- that reference does not exist yet at the point
// PanelComponent's constructor runs. Both lookups resolve the same entry.
FloatingWindowComponent::FloatingWindowComponent(const ConfigKeys::FloatingWindowType key,
                                                 std::unique_ptr<juce::Component> contentToHost,
                                                 const juce::String& title)
    : PanelComponent(ConfigFactory::getInstance().getFloatingWindowConfig(key).getPanelKey()),
      config(ConfigFactory::getInstance().getFloatingWindowConfig(key)),
      content(std::move(contentToHost))
{
    // A navigation level: a bordered section the keyboard steps into.
    setNavigationLevel(true);
    setTitle(title);

    // What the flag was always for: the header draws its floating bar style rather than the docked
    // one, which is how a window reads as lifted off the interface without a second palette.
    setFloating(true);

    if (auto* strip = getHeader())
    {
        strip->setTitle(title);

        // Rewires what PanelComponent's constructor just set. Its close() detaches the panel and
        // calls delete on itself under a non-editor parent -- and a window IS under one -- so it
        // would self-destruct while the layer that owns it still held a unique_ptr to it.
        strip->onClose = [this] { if (onCloseRequested) onCloseRequested(); };

        // Registered on the header AND its children, because the press that starts a drag lands on
        // the strip itself and has to be told apart from a press on the close button.
        strip->addMouseListener(this, true);

        // Moving a window changes the view, so manual mode leaves its title bar working.
        ManualAnchor::markChrome(*strip);

        // A copy, since detaching moves this window's content out and destroys the window.
        const auto detach = [this] { if (const auto handler = onDetachRequested) handler(); };
        auto* provider = dynamic_cast<TitleBarAccessoryProvider*>(content.get());

        if (provider == nullptr || ! provider->adoptWindowAction("Detach", detach))
        {
            windowMenu = std::make_unique<WindowMenuComponent>(config.getMenuButtonKey(), config.getMenuKey());
            windowMenu->setEntries({ { "Detach", "detach", {} } }, [detach](const juce::String&) { detach(); });
            strip->setAccessories({ windowMenu.get() }, strip->getHeaderHeight());
        }

        if (provider != nullptr)
            strip->setLeadingAccessory(provider->getTitleBarAccessory(), provider->getTitleBarAccessoryWidth());
    }

    if (content != nullptr)
        addAndMakeVisible(content.get());

    constrainer.setMinimumSize(config.getMinWidth(), config.getMinHeight());

    // JUCE's own grip and constrainer rather than hand-rolled drag arithmetic. The constrainer is
    // what makes a resize below the minimum clamp instead of inverting the window.
    resizeGrip = std::make_unique<juce::ResizableCornerComponent>(this, &constrainer);
    addAndMakeVisible(resizeGrip.get());
    ManualAnchor::markChrome(*resizeGrip);

    // A window takes focus, and KEEPS tab traversal inside itself: a keyboard focus container is
    // what stops Tab walking out of an open editor into the panels behind it, which would make a
    // window a hole in the editor's navigation rather than a place in it.
    setWantsKeyboardFocus(true);
    setFocusContainerType(FocusContainerType::keyboardFocusContainer);

    setSize(config.getDefaultWidth(), config.getDefaultHeight());
}

FloatingWindowComponent::~FloatingWindowComponent()
{
    // The window menu and the content are destroyed after this body runs, so the header lets go of both first.
    if (auto* strip = getHeader())
    {
        strip->setLeadingAccessory(nullptr, 0);
        strip->setAccessories({}, 0);
    }

    // The grip holds a raw pointer to the constrainer declared above it, and a mouse listener on the
    // header outlives neither. Both are torn down here rather than left to declaration order alone,
    // because that order is the only thing that would otherwise be keeping this correct.
    if (auto* strip = getHeader())
        strip->removeMouseListener(this);

    resizeGrip.reset();
}

juce::Rectangle<int> FloatingWindowComponent::contentArea() const
{
    // getContentTop() reads the header's config height and the padding, neither of which needs
    // the base's own pass to have run -- so the band is available before it, and the children can
    // be placed first as PanelComponent requires.
    auto bounds = getContentBounds();
    bounds.setTop(juce::jmax(bounds.getY(), getContentTop()));
    return bounds;
}

std::unique_ptr<juce::Component> FloatingWindowComponent::releaseContent()
{
    if (auto* provider = dynamic_cast<TitleBarAccessoryProvider*>(content.get()))
        provider->adoptWindowAction({}, nullptr);

    if (auto* strip = getHeader())
        strip->setLeadingAccessory(nullptr, 0);

    if (content != nullptr)
        removeChildComponent(content.get());

    return std::move(content);
}

void FloatingWindowComponent::setContentSize(const int width, const int height)
{
    const auto area = contentArea();
    setSize(getWidth() - area.getWidth() + width, getHeight() - area.getHeight() + height);
}

void FloatingWindowComponent::resized()
{
    if (content != nullptr)
        content->setBounds(contentArea());

    if (resizeGrip != nullptr)
    {
        const int grip = config.getResizeGripSize();

        // Against the window's own bottom-right corner rather than the content band's: a grip inset
        // by the padding would leave a strip of border that looks grabbable and is not.
        resizeGrip->setBounds(getWidth() - grip, getHeight() - grip, grip, grip);
    }

    // Chained LAST, as PanelComponent requires and as every other panel here does. Chaining it
    // first was tried and is silently wrong: its child-visibility pass reads the positions this
    // method sets, so with the grip still at (0, 0) it was hidden as "inside the header" and never
    // shown again. Nothing failed -- the grip simply did not draw, and only a screenshot said so.
    PanelComponent::resized();

    if (resizeGrip != nullptr)
        resizeGrip->toFront(false);
}

bool FloatingWindowComponent::keyPressed(const juce::KeyPress& key)
{
    if (key == closeKey())
    {
        if (onCloseRequested)
            onCloseRequested();

        return true;
    }

    // Everything else is refused rather than swallowed, so a window never eats a shortcut its own
    // content might want.
    return false;
}

bool FloatingWindowComponent::isTitleBarEvent(const juce::MouseEvent& event) const
{
    // The strip ITSELF, not its buttons: a press on close is not a grab. HeaderComponent's own
    // children are separate components, so identity is the whole test.
    return event.originalComponent == getHeader();
}

void FloatingWindowComponent::mouseDown(const juce::MouseEvent& event)
{
    // Raised on any press anywhere, including on the content -- clicking a window is what says "work
    // in this one", and requiring the title bar for that would make a window you are editing sink
    // behind one you are not.
    if (onBroughtToFront)
        onBroughtToFront();

    draggingFromTitleBar = isTitleBarEvent(event);

    if (draggingFromTitleBar)
        dragger.startDraggingComponent(this, event);
}

void FloatingWindowComponent::mouseDrag(const juce::MouseEvent& event)
{
    if (! draggingFromTitleBar)
        return;

    // No constrainer passed: keeping the title bar reachable is the LAYER's rule, applied in its own
    // coordinates against its own bounds, and a constrainer here would clamp against this window's
    // parent with a second, disagreeing set of limits.
    dragger.dragComponent(this, event, nullptr);
}
