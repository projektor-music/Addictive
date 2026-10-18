/*
  ==============================================================================

    FloatingWindowComponent.h
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Graphics/Components/General/PanelComponent.h"
#include "Graphics/Configs/Components/FloatingWindowConfig.h"
#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Units/WindowMenuComponent.h"

#include <memory>

//==============================================================================
/**
    One floating window: a panel that hosts arbitrary content, is dragged by its title bar and
    resized from its bottom-right corner.

    **It derives PanelComponent**, so the header, the border, the padding and the config-driven
    styling all come for free -- and it sets `setFloating(true)`, which is what that flag was always
    for: the header then draws its floating bar style instead of the docked one.

    **Composition, not inheritance, for content.** The window holds a `unique_ptr<Component>` and
    sizes it to the content bounds. An editor therefore knows nothing about windows, which is what
    keeps the same content reusable in a different host -- detaching moves it into an OS window
    unchanged.

    **The header's close asks its owner to close it; it does not close itself.** PanelComponent wires
    the header's close to its own close(), which detaches and deletes the panel under a non-editor
    parent -- and a window IS under a non-editor parent, so it would self-destruct while the layer
    that owns it still held a unique_ptr to it. The constructor rewires that callback to
    `onCloseRequested`, and the layer is what acts on it.

    **Drag and resize use the vendored JUCE helpers** rather than hand-rolled arithmetic:
    `juce::ComponentDragger` and `juce::ResizableCornerComponent` with a `ComponentBoundsConstrainer`.
    The constrainer is what enforces the minimum size, so a resize clamps rather than inverting.

    **A drag starts on the header and nowhere else**, and not on the header's own buttons: a press on
    close is not a grab. The window listens on its header and its children and accepts only events
    whose original component is the header itself, which is the same rule the chain strip uses for
    reordering its slots.

    Message thread only, like every component.
*/
class FloatingWindowComponent  : public PanelComponent
{
public:
    /**
        Resolves `key`'s config, takes ownership of `content`, and builds the title bar and grip.

        Throws if `key` was never registered.

        @param key     Which floating-window style to draw.
        @param content The component this window hosts. Must not be null.
        @param title   What the title bar draws.
    */
    FloatingWindowComponent(ConfigKeys::FloatingWindowType key,
                            std::unique_ptr<juce::Component> content,
                            const juce::String& title);

    ~FloatingWindowComponent() override;

    /**
        Fired when the title bar's close button is pressed.

        A request rather than an action: the window does not own itself, so it cannot destroy itself
        without leaving the layer holding a dangling pointer.
    */
    std::function<void()> onCloseRequested;

    /** Fired when the window is pressed anywhere, so its owner can raise it. */
    std::function<void()> onBroughtToFront;

    /** Fired when the title-bar menu's Detach is chosen; the layer performs it, deferred. */
    std::function<void()> onDetachRequested;

    /** Takes the hosted content back out, leaving the window empty, for the layer's detach. */
    [[nodiscard]] std::unique_ptr<juce::Component> releaseContent();

    void resized() override;

    /** Starts a title-bar drag, and raises the window whatever was pressed. */
    void mouseDown(const juce::MouseEvent& event) override;

    /** Moves the window while a title-bar drag is running. */
    void mouseDrag(const juce::MouseEvent& event) override;

    /**
        Closes the window on Escape, and lets everything else through.

        Escape rather than a chord because a floating window is modeless: the key that dismisses it
        should be the one that dismisses anything transient. Returns false for every other key, so a
        window never swallows a shortcut its content might want.
    */
    bool keyPressed(const juce::KeyPress& key) override;

    /**
        The content this window hosts, or nullptr.

        Exposed so a caller can identify a window by what is inside it -- the layer addresses windows
        by id, but a test asserting that closing a window destroyed its content needs the content.
    */
    [[nodiscard]] juce::Component* getContent() const noexcept { return content.get(); }

    /** The constrainer enforcing this window's minimum size, so an owner can resize it safely. */
    [[nodiscard]] juce::ComponentBoundsConstrainer& getConstrainer() noexcept { return constrainer; }

    /** Resizes the window so its content area is `width` x `height`, title bar, border and padding added around it. */
    void setContentSize(int width, int height);

    /** The key that closes a focused window. Named so a test asserts the same key the window uses. */
    [[nodiscard]] static juce::KeyPress closeKey() { return juce::KeyPress(juce::KeyPress::escapeKey); }

private:
    /** The rectangle resized() gives the content: the content bounds below the header. */
    [[nodiscard]] juce::Rectangle<int> contentArea() const;

    /** Whether `event` began on the title bar itself rather than on one of its buttons. */
    [[nodiscard]] bool isTitleBarEvent(const juce::MouseEvent& event) const;

    const FloatingWindowConfig& config;

    std::unique_ptr<juce::Component> content;

    std::unique_ptr<WindowMenuComponent> windowMenu;

    // JUCE's own helpers, from the vendored copy. The constrainer is declared BEFORE the grip that
    // holds a pointer to it, so it is still alive when that grip is destroyed.
    juce::ComponentBoundsConstrainer constrainer;
    juce::ComponentDragger dragger;
    std::unique_ptr<juce::ResizableCornerComponent> resizeGrip;

    // Whether the press that started the current gesture landed on the title bar. Without it a drag
    // begun on the content would move the window, since mouseDrag() sees every child's events.
    bool draggingFromTitleBar = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FloatingWindowComponent)
};
