/*
  ==============================================================================

    OsWindowComponent.h
    Created: 2 Oct 2026 9:18:09pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <functional>
#include <memory>

//==============================================================================

/**
    Hosts one component in its own top-level OS window, with the platform's native title bar.

    Not always on top, so the host application can cover it. Its close button only REQUESTS a close, like
    FloatingWindowComponent's, because the owner decides what closing means and when it is safe.
*/
class OsWindowComponent  : public juce::DocumentWindow
{
public:
    /**
        Takes ownership of `content`, sizes the window to `width` x `height`, centres it and shows it.

        Resizable, with close and minimise buttons, filled with ColorManager::Background_1.
    */
    OsWindowComponent(const juce::String& title, std::unique_ptr<juce::Component> content, int width, int height);

    /** Fired when the title bar's close button is pressed. */
    std::function<void()> onCloseRequested;

    /** Calls a stack copy of onCloseRequested, and nothing else. */
    void closeButtonPressed() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OsWindowComponent)
};
