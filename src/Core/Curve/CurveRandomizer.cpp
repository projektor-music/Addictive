/*
  ==============================================================================

    CurveRandomizer.cpp
    Created: 6 Dec 2026 8:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#include "CurveRandomizer.h"

#include "Core/Curve/DrawableCurve.h"
#include "Core/Randomization/Randomization.h"

//==============================================================================

void CurveRandomizer::randomize(DomainStateRegistry& domainState, const DomainStateRegistry::Handle handle, juce::Random& random)
{
    // Read first, which is what gives the curve its entry's capacity.
    DrawableCurve curve;
    curve.readFrom(domainState, handle);

    while (curve.getPointCount() > DrawableCurve::minPoints)
        curve.removePoint(1);

    curve.movePoint(0, 0.0f, random.nextFloat());
    curve.movePoint(1, 1.0f, random.nextFloat());

    const int most = juce::jmin(mostPoints, curve.getCapacity());
    const int count = fewestPoints + random.nextInt(juce::jmax(1, most - fewestPoints + 1));

    for (int point = DrawableCurve::minPoints; point < count; ++point)
        curve.addPoint(random.nextFloat(), random.nextFloat());

    for (int segment = 0; segment + 1 < curve.getPointCount(); ++segment)
        curve.setSegmentShape(segment, random.nextFloat());

    curve.writeTo(domainState, handle);
}

void CurveRandomizer::vary(DomainStateRegistry& domainState, const DomainStateRegistry::Handle handle, const float amount,
                           juce::Random& random)
{
    DrawableCurve curve;
    curve.readFrom(domainState, handle);

    for (int index = 0; index < curve.getPointCount(); ++index)
    {
        const auto point = curve.getPoint(index);
        curve.movePoint(index, Randomization::nudge(point.x, amount, random), Randomization::nudge(point.y, amount, random));
    }

    for (int segment = 0; segment + 1 < curve.getPointCount(); ++segment)
        curve.setSegmentShape(segment, Randomization::nudge(curve.getPoint(segment).shape, amount, random));

    curve.writeTo(domainState, handle);
}
