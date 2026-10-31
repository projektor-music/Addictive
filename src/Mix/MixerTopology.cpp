/*
  ==============================================================================

    MixerTopology.cpp
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "MixerTopology.h"

//==============================================================================

namespace
{
    enum class Mark { Unvisited, OnStack, Done };

    void visit(const int slot, const MixerTopology::Edges& edges, std::array<Mark, MixerTopology::slots>& marks,
               MixerTopology::Edges& feedback) noexcept
    {
        marks[(size_t) slot] = Mark::OnStack;

        for (int destination = 0; destination < MixerTopology::slots; ++destination)
        {
            if ((edges[(size_t) slot] & (1 << destination)) == 0)
                continue;

            if (marks[(size_t) destination] == Mark::OnStack)
                feedback[(size_t) slot] = (juce::uint8) (feedback[(size_t) slot] | (1 << destination));
            else if (marks[(size_t) destination] == Mark::Unvisited)
                visit(destination, edges, marks, feedback);
        }

        marks[(size_t) slot] = Mark::Done;
    }
}

MixerTopology::Result MixerTopology::compute(const Edges& edges) noexcept
{
    Result result;
    std::array<Mark, slots> marks {};

    for (int slot = 0; slot < slots; ++slot)
        if (marks[(size_t) slot] == Mark::Unvisited)
            visit(slot, edges, marks, result.feedback);

    // The lowest slot whose sources are placed goes next, so slots with no edges stay in ascending order.
    int placed = 0;

    for (int position = 0; position < slots; ++position)
    {
        for (int slot = 0; slot < slots; ++slot)
        {
            if ((placed & (1 << slot)) != 0)
                continue;

            bool ready = true;

            for (int source = 0; source < slots; ++source)
            {
                const int forward = edges[(size_t) source] & ~result.feedback[(size_t) source];
                ready = ready && ((forward & (1 << slot)) == 0 || (placed & (1 << source)) != 0);
            }

            if (ready)
            {
                result.order[(size_t) position] = slot;
                placed |= 1 << slot;
                break;
            }
        }
    }

    return result;
}
