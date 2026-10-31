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

    /** Tarjan's strongly connected components over fixed arrays. */
    struct Components
    {
        void visit(const int slot) noexcept
        {
            order[(size_t) slot] = low[(size_t) slot] = ++counter;
            stack[(size_t) stackSize++] = slot;
            onStack[(size_t) slot] = true;

            for (int destination = 0; destination < MixerTopology::slots; ++destination)
            {
                if ((edges[(size_t) slot] & (1 << destination)) == 0)
                    continue;

                if (order[(size_t) destination] == 0)
                {
                    visit(destination);
                    low[(size_t) slot] = juce::jmin(low[(size_t) slot], low[(size_t) destination]);
                }
                else if (onStack[(size_t) destination])
                {
                    low[(size_t) slot] = juce::jmin(low[(size_t) slot], order[(size_t) destination]);
                }
            }

            if (low[(size_t) slot] != order[(size_t) slot])
                return;

            const bool isCycle = stack[(size_t) stackSize - 1] != slot || (edges[(size_t) slot] & (1 << slot)) != 0;

            for (int member = -1; member != slot;)
            {
                member = stack[(size_t) --stackSize];
                onStack[(size_t) member] = false;
                group[(size_t) member] = isCycle ? groupCount : -1;
            }

            groupCount += isCycle ? 1 : 0;
        }

        const MixerTopology::Edges& edges;
        std::array<int, MixerTopology::slots>& group;

        std::array<int, MixerTopology::slots> order {}, low {}, stack {};
        std::array<bool, MixerTopology::slots> onStack {};
        int counter = 0, stackSize = 0, groupCount = 0;
    };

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

    Components components { edges, result.group };

    for (int slot = 0; slot < slots; ++slot)
        if (components.order[(size_t) slot] == 0)
            components.visit(slot);

    // Whether every forward source of `slot` is placed, leaving out `ignoredGroup`'s own members.
    int placed = 0;

    const auto sourcesPlaced = [&](const int slot, const int ignoredGroup)
    {
        for (int source = 0; source < slots; ++source)
        {
            const int forward = edges[(size_t) source] & ~result.feedback[(size_t) source];

            if ((forward & (1 << slot)) != 0 && (placed & (1 << source)) == 0
                && (ignoredGroup < 0 || result.group[(size_t) source] != ignoredGroup))
                return false;
        }

        return true;
    };

    // The lowest ready slot goes next, so slots with no edges stay in ascending order; a group goes
    // whole, so nothing it reads can land between its members.
    for (int position = 0; position < slots;)
    {
        for (int slot = 0; slot < slots; ++slot)
        {
            if ((placed & (1 << slot)) != 0)
                continue;

            const int group = result.group[(size_t) slot];
            bool ready = true;

            for (int member = 0; member < slots; ++member)
                if (member == slot || (group >= 0 && result.group[(size_t) member] == group))
                    ready = ready && sourcesPlaced(member, group);

            if (! ready)
                continue;

            if (group < 0)
            {
                result.order[(size_t) position++] = slot;
                placed |= 1 << slot;
                break;
            }

            // Forward edges inside the group still decide its members' order.
            for (int remaining = 1; remaining > 0;)
            {
                remaining = 0;

                for (int member = 0; member < slots; ++member)
                {
                    if (result.group[(size_t) member] != group || (placed & (1 << member)) != 0)
                        continue;

                    if (sourcesPlaced(member, -1))
                    {
                        result.order[(size_t) position++] = member;
                        placed |= 1 << member;
                        ++remaining;
                        break;
                    }
                }
            }

            break;
        }
    }

    return result;
}
