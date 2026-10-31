/*
  ==============================================================================

    HarmonicKernels.cpp
    Created: 6 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Generate/Overtone/Kernels/HarmonicKernels.h"

namespace HarmonicKernels
{
    Selection select() noexcept
    {
        if (juce::SystemStats::hasAVX2() && juce::SystemStats::hasFMA3())
            return { renderAvx2Fma, "AVX2+FMA" };

        return { renderSse2, "SSE2" };
    }

    ModulatedFunction selectModulated() noexcept
    {
        return juce::SystemStats::hasAVX2() && juce::SystemStats::hasFMA3() ? renderModulatedAvx2 : renderModulatedSse2;
    }
}
