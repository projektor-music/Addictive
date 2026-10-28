/*
  ==============================================================================

    TextBearing.h
    Created: 28 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/** A widget that draws one run of text into a box, described the way the layout lint measures it. */
class TextBearing
{
public:
    virtual ~TextBearing() = default;

    /** The text the widget draws right now. */
    [[nodiscard]] virtual juce::String getDrawnText() const = 0;

    /** The font it draws with, at the height it resolves. */
    [[nodiscard]] virtual juce::Font getDrawnFont() const = 0;

    /** The box the text is laid into, in the widget's coordinates. */
    [[nodiscard]] virtual juce::Rectangle<int> getTextBox() const = 0;

    /** The box its outline is drawn on, in the widget's coordinates; empty when it draws none. */
    [[nodiscard]] virtual juce::Rectangle<int> getOutlineBox() const = 0;

    /** The outline's thickness; 0 when it draws none. */
    [[nodiscard]] virtual float getOutlineThickness() const = 0;

    /** How the text is justified in its box. */
    [[nodiscard]] virtual juce::Justification getTextJustification() const = 0;

    /** How many lines the text may wrap onto. */
    [[nodiscard]] virtual int getTextMaxLines() const { return 1; }
};
