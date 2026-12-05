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
#if HARMONIC_KERNELS_X64
        if (juce::SystemStats::hasAVX2() && juce::SystemStats::hasFMA3())
            return { renderAvx2Fma, "AVX2+FMA" };

        return { renderSse2, "SSE2" };
#else
        return { renderPortable, "Portable" };
#endif
    }

    ModulatedFunction selectModulated() noexcept
    {
#if HARMONIC_KERNELS_X64
        return juce::SystemStats::hasAVX2() && juce::SystemStats::hasFMA3() ? renderModulatedAvx2 : renderModulatedSse2;
#else
        return renderModulatedPortable;
#endif
    }
}
