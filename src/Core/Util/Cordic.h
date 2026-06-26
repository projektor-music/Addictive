/*
  ==============================================================================

    Cordic.h
    Created: 19 Dec 2025 7:50:24pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <array>
#include <cmath>

//==============================================================================
/*
*/

namespace Cordic
{
    constexpr int iterations = 16;

    // was also constexpr but that causes compile errors, see if there is a way to keep that maybe or if it is ok like this
    inline std::array<float, iterations> angleTable = {
        std::atan(1.0f),
        std::atan(0.5f),
        std::atan(0.25f),
        std::atan(0.125f),
        std::atan(0.0625f),
        std::atan(0.03125f),
        std::atan(0.015625f),
        std::atan(0.0078125f),
        std::atan(0.00390625f),
        std::atan(0.001953125f),
        std::atan(0.0009765625f),
        std::atan(0.00048828125f),
        std::atan(0.000244140625f),
        std::atan(0.0001220703125f),
        std::atan(0.00006103515625f),
        std::atan(0.000030517578125f)
    };

    struct ReducedAngle
    {
        float theta; 
        float sign;  
    };

    constexpr float gain = 0.607252935f;

    float sin(float angle);

    float cos(float angle);

    ReducedAngle reduceAngleForCordic(float phi);

    std::pair<float, float> core_cordic(float domainAngle);
}