/*
  ==============================================================================

    TitleBarAccessoryProvider.h
    Created: 23 Oct 2026 10:24:35pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <functional>

//==============================================================================
/** Content that puts one component it owns into whatever title bar hosts it. */
class TitleBarAccessoryProvider
{
public:
    virtual ~TitleBarAccessoryProvider() = default;

    /** The component to show, owned by the content; nullptr shows nothing. */
    [[nodiscard]] virtual juce::Component* getTitleBarAccessory() = 0;

    /** Its width in pixels; it is given the title bar's full height. */
    [[nodiscard]] virtual int getTitleBarAccessoryWidth() const = 0;

    /**
        Offered the hosting window's own menu action, named `label`, so the accessory can carry it instead of a second menu.

        @returns true when adopted, and the window then shows no menu of its own. An empty `action` withdraws an earlier one.
    */
    virtual bool adoptWindowAction(const juce::String& label, std::function<void()> action)
    {
        juce::ignoreUnused(label, action);
        return false;
    }
};
