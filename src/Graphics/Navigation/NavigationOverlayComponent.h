/*
  ==============================================================================

    NavigationOverlayComponent.h
    Created: 4 Oct 2026 5:15:25pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <memory>

#include "Graphics/Navigation/NavigationController.h"

//==============================================================================
/**
    Draws the navigation ring over the whole editor: Color_1 while navigating, Color_2 and thicker
    while adjusting, nothing while the ring is hidden or the target is not showing, drawn inside a
    root region and outside everything else.

    Mouse-transparent everywhere. Must be the editor's frontmost child.
    Threading: message thread only.
*/
class NavigationOverlayComponent  : public juce::Component
{
public:
    /** `controller` must outlive this; this takes over its onChanged. */
    explicit NavigationOverlayComponent(NavigationController& controller);
    ~NavigationOverlayComponent() override;

    void paint(juce::Graphics& g) override;

private:
    /** Re-reads the selection, re-targets the movement watcher, and repaints. */
    void refresh();

    /** Repaints whenever the target or any ancestor moves, so a scrolled viewport carries the ring. */
    class TargetWatcher  : public juce::ComponentMovementWatcher
    {
    public:
        /** Watches `target` for as long as this lives, repainting `owner` on every move. */
        TargetWatcher(juce::Component& target, NavigationOverlayComponent& owner);
        /** Repaints the owner. */
        void componentMovedOrResized(bool wasMoved, bool wasResized) override;
        void componentPeerChanged() override {}
        /** Repaints the owner. */
        void componentVisibilityChanged() override;
    private:
        NavigationOverlayComponent& owner;
    };

    NavigationController& controller;
    std::unique_ptr<TargetWatcher> watcher;
    juce::Component::SafePointer<juce::Component> watched;
};
