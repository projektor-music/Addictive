/*
  ==============================================================================

    Cordic.cpp
    Created: 19 Dec 2025 7:50:24pm
    Author:  Projektor

  ==============================================================================
*/

#include "Cordic.h"

//==============================================================================

float Cordic::sin(float angle)
{
    Cordic::ReducedAngle r = reduceAngleForCordic(angle);

    return r.sign * core_cordic(r.theta).second;
}

float Cordic::cos(float angle)
{
    Cordic::ReducedAngle r = reduceAngleForCordic(angle);

    return r.sign * core_cordic(r.theta).first;
}

Cordic::ReducedAngle Cordic::reduceAngleForCordic(float phi)
{
    Cordic::ReducedAngle r;

    if (phi < juce::MathConstants<float>::halfPi)
    {
        // Quadrant I
        r.theta = phi;
        r.sign = 1.0f;
    }
    else if (phi < juce::MathConstants<float>::pi)
    {
        // Quadrant II
        r.theta = juce::MathConstants<float>::pi - phi;
        r.sign = 1.0f;
    }
    else if (phi < (juce::MathConstants<float>::pi * 3) / 2)
    {
        // Quadrant III
        r.theta = phi - juce::MathConstants<float>::pi;
        r.sign = -1.0f;
    }
    else
    {
        // Quadrant IV
        r.theta = juce::MathConstants<float>::twoPi - phi;
        r.sign = -1.0f;
    }

    return r;
}

std::pair<float, float> Cordic::core_cordic(float angle)
{

    float x = Cordic::gain;
    float y = 0.0f;
    float z = angle;

    for (int i = 0; i < Cordic::iterations; ++i)
    {
		// determine the direction of rotation
        float di = (z >= 0.0f) ? 1.0f : -1.0f;

		// perform the rotation by updating both x and y coordinates
        float xNew = x - di * y * std::ldexp(1.0f, -i);
        float yNew = y + di * x * std::ldexp(1.0f, -i);

        // calculate the next angle increment
        z -= di * Cordic::angleTable[i];

		// update x and y for the next iteration
        x = xNew;
        y = yNew;
    }

    return { x,y };
}
