/*
  ==============================================================================

    MixerTopology.h
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <array>

#include "Core/Util/Constants.h"

//==============================================================================
/** The evaluation order of the matrix slots, from which cells are live. Pure and allocation-free. */
class MixerTopology
{
public:
    static constexpr int slots = Constants::matrixSlotCount;

    /** One bit per destination, per source: bit d of edges[s] means s modulates d. */
    using Edges = std::array<juce::uint8, slots>;

    /** One set of edges resolved into a walk. */
    struct Result
    {
        /** Every slot, sources before destinations wherever the graph allows. */
        std::array<int, slots> order {};

        /** Bit d of feedback[s]: edge s to d closes a cycle or is a self-edge, so it reads the previous sample. */
        Edges feedback {};
    };

    /** Depth-first over ascending slots: an edge to a slot still on the stack is a feedback edge. */
    [[nodiscard]] static Result compute(const Edges& edges) noexcept;
};
