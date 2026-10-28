/*
  ==============================================================================

    BoxPainter.cpp
    Created: 28 Oct 2026 6:54:15pm
    Author:  Projektor

  ==============================================================================
*/

#include "BoxPainter.h"

//==============================================================================

void BoxPainter::paint(juce::Graphics& g, const juce::Rectangle<float> box, const juce::Colour fill,
                       const juce::Colour outline, const float outlineWidth, const float rounding)
{
    g.setColour(fill);

    if (rounding <= 0.0f)
        g.fillRect(box);
    else
        g.fillRoundedRectangle(box, rounding);

    paintOutline(g, box, outline, outlineWidth, rounding);
}

void BoxPainter::paintOutline(juce::Graphics& g, const juce::Rectangle<float> box, const juce::Colour outline,
                              const float outlineWidth, const float rounding)
{
    if (outlineWidth <= 0.0f)
        return;

    g.setColour(outline);

    // drawRect already keeps its stroke inside the rectangle; drawRoundedRectangle centres it on the
    // path, so the path moves in by half a stroke and its radius shrinks to keep the outer curve.
    if (rounding <= 0.0f)
        g.drawRect(box, outlineWidth);
    else
        g.drawRoundedRectangle(box.reduced(outlineWidth * 0.5f), juce::jmax(0.0f, rounding - outlineWidth * 0.5f),
                               outlineWidth);
}
