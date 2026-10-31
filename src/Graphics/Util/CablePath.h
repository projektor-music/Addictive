/*
  ==============================================================================

    CablePath.h
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/** The one cable shape, shared by the Effects canvas and the OSC tab's routing strip. */
class CablePath
{
public:
    CablePath() = delete;

    /** A horizontal-tangent Bezier from `from` to `to`: control points at +/- max(40 px, |dx| / 2) along x. */
    [[nodiscard]] static juce::Path between(const juce::Point<float> from, const juce::Point<float> to)
    {
        const float tangent = juce::jmax(minimumTangent, std::abs(to.x - from.x) / 2.0f);

        juce::Path path;
        path.startNewSubPath(from);
        path.cubicTo(from.translated(tangent, 0.0f), to.translated(-tangent, 0.0f), to);
        return path;
    }

private:
    // The bend a short cable keeps, so it never kinks into a straight stub.
    static constexpr float minimumTangent = 40.0f;
};
