/*
  ==============================================================================

    Relayout.h
    Created: 2 Oct 2026 9:18:08pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================

/** Re-runs layout over a whole component tree, for a config edit that changed sizes nobody resized. */
class Relayout
{
public:
    Relayout() = delete;

    /** Calls resized() on `root` and then on every descendant, parents before children, then repaints `root`. */
    static void wholeTree(juce::Component& root)
    {
        resizeTree(root);
        root.repaint();
    }

private:
    /** Calls resized() on `component`, then recurses into the children it has after that layout. */
    static void resizeTree(juce::Component& component)
    {
        component.resized();

        // A copy, so a resized() further down that adds or removes children cannot invalidate the walk.
        const auto children = component.getChildren();

        for (auto* child : children)
            resizeTree(*child);
    }
};
