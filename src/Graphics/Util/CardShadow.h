/*
  ==============================================================================

    CardShadow.h
    Created: 6 Dec 2026 6:45:00pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
    The slight shadow down and to the right that a free-standing card casts on whatever it sits on.

    A component cannot paint outside its own bounds, so a card's parent paints the shadow before its
    children paint, either through paintBehindChildren() for marked children or paint() for a box it
    draws itself.

    Message thread only.
*/
class CardShadow final
{
public:
    /** Nothing to construct: this type is a named scope for shared functions, not an object. */
    CardShadow() = delete;

    /** How far the shadow reaches past a card's right and bottom edges, in pixels. */
    static constexpr int depth = 3;

    /** Each layer's opacity; the `depth` layers overlap most nearest the card. */
    static constexpr float layerOpacity = 0.1f;

    /** Paints the shadow of a card at `cardBounds` in `g`'s coordinates with `cornerRadius` rounding; call before the card paints. */
    static void paint(juce::Graphics& g, juce::Rectangle<float> cardBounds, float cornerRadius);

    /** Marks or unmarks `card` as casting a shadow of `cornerRadius`, which paintBehindChildren() reads. */
    static void setCasting(juce::Component& card, bool casts, float cornerRadius = 0.0f);

    /** Paints the shadow of every visible child of `parent` that setCasting() marked, from its bounds in `parent`; call first in `parent`'s paint(). */
    static void paintBehindChildren(juce::Graphics& g, const juce::Component& parent);
};
