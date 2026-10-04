/*
  ==============================================================================

    NavigationHost.h
    Created: 4 Oct 2026 8:54:46pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
    What the editor implements so a popup raised inside it can find it, ask whether keyboard
    navigation mode is on, and be added where navigation reaches it.

    Threading: message thread only.
*/
class NavigationHost
{
public:
    virtual ~NavigationHost();

    /** Whether keyboard navigation mode is on in this host. */
    [[nodiscard]] virtual bool isKeyboardNavigationEnabled() const = 0;

    /** This host as a component, whose coordinates a popup is placed in. */
    [[nodiscard]] virtual juce::Component& asNavigationHostComponent() = 0;

    /** Adds `popup` as a visible child, behind the navigation ring. */
    virtual void addNavigablePopup(juce::Component& popup) = 0;

    /** The nearest host at or above `component`, or nullptr outside one. */
    [[nodiscard]] static NavigationHost* findFor(juce::Component& component);
};
