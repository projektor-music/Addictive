/*
  ==============================================================================

    BoxPainter.h
    Created: 28 Oct 2026 6:54:15pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================

/**
    Draws a box's fill and outline as one shape.

    The outline is stroked wholly inside `box`, and the fill uses the outline's outer rounding, so no
    fill shows outside a rounded outline and no stroke reaches past the box.
*/
namespace BoxPainter
{
    /** Fills `box` with `fill`, then strokes `outlineWidth` of `outline` inside its edge; a width of 0 draws no outline. */
    void paint(juce::Graphics& g, juce::Rectangle<float> box, juce::Colour fill, juce::Colour outline,
               float outlineWidth, float rounding);

    /** Strokes only the outline, inside `box`'s edge. */
    void paintOutline(juce::Graphics& g, juce::Rectangle<float> box, juce::Colour outline,
                      float outlineWidth, float rounding);
}
