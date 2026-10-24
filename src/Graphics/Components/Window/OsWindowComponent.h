/*
  ==============================================================================

    OsWindowComponent.h
    Created: 2 Oct 2026 9:18:09pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Graphics/Configs/ConfigKeys.h"

#include <functional>
#include <memory>

//==============================================================================

/**
    Hosts one component in its own OS window under a strip carrying the window menu with Attach, unless the content's accessory adopts it; native title bar, not always on top.

    Its close button only REQUESTS a close, like FloatingWindowComponent's, because the owner decides what closing means and when it is safe.
*/
class OsWindowComponent  : public juce::DocumentWindow
{
public:
    /** Takes ownership of `content` at its current size, below a strip styled by `key`'s config; centres and shows the window. */
    OsWindowComponent(ConfigKeys::FloatingWindowType key, const juce::String& title, std::unique_ptr<juce::Component> content);

    /** Out of line, because the frame type is only declared here. */
    ~OsWindowComponent() override;

    /** Fired when the native close button is pressed. */
    std::function<void()> onCloseRequested;

    /** Fired when the strip menu's Attach is chosen. */
    std::function<void()> onAttachRequested;

    /** Calls a stack copy of onCloseRequested, and nothing else. */
    void closeButtonPressed() override;

    /** The hosted content, or nullptr once released. */
    [[nodiscard]] juce::Component* getContent() const noexcept;

    /** Takes the hosted content back out, leaving the window empty, for the layer's attach. */
    [[nodiscard]] std::unique_ptr<juce::Component> releaseContent();

private:
    /** The strip and the content below it; the window's content component. Declared in the .cpp. */
    class Frame;
    std::unique_ptr<Frame> frame;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OsWindowComponent)
};
