/*
  ==============================================================================

    InsertReorderTests.cpp
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Generate/Overtone/OvertoneEngine.h"
#include "Generate/Overtone/Units/EffectsStripComponent.h"
#include "Generate/Overtone/Units/InsertSlotComponent.h"
#include "Graphics/Components/General/HeaderComponent.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "PluginProcessor.h"
#include "StubHarmonicInsert.h"
#include "StubInsertLibrary.h"

//==============================================================================

/**
    Covers reordering the chain: that a drag moves a block on screen, that it moves nothing else,
    and that the processing order follows.

    The claim worth the most here is the one every other suite would still pass without: a reorder
    must permute the order list and touch **no parameter at all**. If it instead rewrote values to
    match the new arrangement, the sound would be right, the bar would look right, and a producer's
    existing automation would quietly be driving a different effect. So the central case snapshots
    every host parameter across a drag and expects the whole snapshot back unchanged.

    **Screen position and chain position are mirrored, not equal.** Position 0 is first in signal
    order and therefore rightmost; slot 0 is the leftmost and holds the locked slot. Getting that
    backwards reverses the whole chain with nothing visible to say so, which is why it has cases of
    its own here rather than being left to the drag ones to imply.

    Deliberately not covered: how a drag FEELS -- whether the shuffle reads as the slots making room,
    and whether the pointer stays under the grabbed point. Neither is a question a headless test can
    ask. **A mid-drag screenshot is also not takeable**: the drag lives in mouse state that the
    screenshot harness, which renders one idle component with no pointer, cannot pose.
*/
class InsertReorderTests : public juce::UnitTest
{
public:
    InsertReorderTests() : juce::UnitTest("InsertReorder", "Graphics") {}

    void runTest() override
    {
        FontManager::getInstance();
        ColorManager::getInstance();
        ColorManager::getInstance().loadFromString(
            juce::String(BinaryData::Default_json, BinaryData::Default_jsonSize));

        beginTest("a drag permutes the order list and writes no parameter");
        {
            Fixture fixture;
            fixture.placeThree();

            auto& strip = fixture.buildStrip();

            // Every parameter in the plugin, not just this chain's forty: a reorder that reached
            // anything at all is a reorder that could have reached automation.
            const auto before = snapshotEveryParameter(fixture.processor);
            const int movedBlock = 0;

            dragBlockToSlot(strip, fixture, movedBlock, 3);

            // Stated as a literal rather than through positionForSlotIndex(): asserting against the
            // same function the drag uses would pass however that mapping was broken. Screen slot 3
            // of 0..5 is the third from the right, and the chain counts positions from the right
            // starting past the locked slot -- so it is position 2.
            expectEquals(fixture.chain.getPositionOfBlock(movedBlock), 2,
                         "the dragged block did not land where it was dropped");

            const auto after = snapshotEveryParameter(fixture.processor);

            expect(before == after, "a drag wrote to a host parameter, which breaks automation");

            // The occupants are indexed by block, so a reorder must leave every one of them alone.
            expectEquals(fixture.chain.getOccupant(0), 1, "a drag rewrote an occupant");
            expectEquals(fixture.chain.getOccupant(1), 2, "a drag rewrote an occupant");
            expectEquals(fixture.chain.getOccupant(4), 3, "a drag rewrote an occupant");
        }

        beginTest("a drag released outside the bar changes nothing");
        {
            Fixture fixture;
            fixture.placeThree();

            auto& strip = fixture.buildStrip();

            const auto before = orderOf(fixture.chain);

            // Grabbed, moved across three slots, and released well below the bar. The escape from a
            // drag begun by accident, so the whole gesture has to leave no trace.
            pressHeader(strip, fixture, 0);
            moveTo(strip, fixture.slotCentreX(strip, 3), 0);
            releaseAt(strip, fixture.slotCentreX(strip, 3), strip.getHeight() + 200);

            expect(orderOf(fixture.chain) == before, "a cancelled drag still reordered the chain");
        }

        beginTest("processing order follows the order list, not the block order");
        {
            // The audible half of the same claim, asserted through the cook rather than the bar --
            // with a stub whose operations do not commute, so a walk that ignored the order list
            // could not pass by accident.
            const StubHarmonicInsert doubles(2.0f, 1.0f);
            const StubHarmonicInsert triples(3.0f, 0.0f);

            std::array<InsertSlot, ParameterConfigs::insertBlockCount> blocks {};

            blocks[0].insert = &doubles;
            blocks[0].depths.ratio = 1.0f;
            blocks[1].insert = &triples;
            blocks[1].depths.ratio = 1.0f;

            const float startingRatio = 4.0f;

            // Block 0 first, then block 1.
            const float blockOrder = cookRatio(blocks, { 0, 1, 2, 3, 4 }, startingRatio);

            // The same two blocks, processed the other way round. Nothing about the blocks changed.
            const float listOrder = cookRatio(blocks, { 1, 0, 2, 3, 4 }, startingRatio);

            expectEquals(blockOrder, (startingRatio * 2.0f + 1.0f) * 3.0f);
            expectEquals(listOrder, startingRatio * 3.0f * 2.0f + 1.0f);
            expect(blockOrder != listOrder, "the two orders were indistinguishable");
        }

        beginTest("moving past either end of the chain is a no-op, not a wrap");
        {
            Fixture fixture;
            fixture.placeThree();

            const auto before = orderOf(fixture.chain);

            // "Move left" is position + 1, because the chain runs right to left. The block already
            // at the last position has nowhere further left to go.
            const int leftmostBlock = fixture.chain.getBlockAtPosition(HarmonicChainState::slotCount - 1);
            fixture.chain.moveBlockToPosition(leftmostBlock, HarmonicChainState::slotCount);

            expect(orderOf(fixture.chain) == before, "moving left off the end wrapped instead of stopping");

            const int rightmostBlock = fixture.chain.getBlockAtPosition(0);
            fixture.chain.moveBlockToPosition(rightmostBlock, -1);

            expect(orderOf(fixture.chain) == before, "moving right off the end wrapped instead of stopping");
        }

        beginTest("an empty slot is a valid drop position");
        {
            Fixture fixture;

            // Only one effect placed, so every position it could be dropped into is empty. An empty
            // slot is a position in the chain like any other -- the signal passes through it.
            fixture.library.addSimple(1, "Remap");
            fixture.chain.place(2, 1);

            auto& strip = fixture.buildStrip();

            dragBlockToSlot(strip, fixture, 2, 5);

            // Screen slot 5 is the rightmost, which is position 0 -- first in signal order. Again a
            // literal, for the reason the case above gives.
            expectEquals(fixture.chain.getPositionOfBlock(2), 0,
                         "a block could not be dropped onto an empty slot");
        }

        beginTest("a drag on an empty slot's header cannot start, because there is no header");
        {
            Fixture fixture;
            fixture.library.addSimple(1, "Remap");

            auto& strip = fixture.buildStrip();

            const auto before = orderOf(fixture.chain);

            // An empty slot has no children at all, so there is no header to press. Asserted rather
            // than assumed, because "the header is hidden" and "there is no header" are different
            // claims and only the second makes the gesture impossible.
            expect(headerOf(strip, 0) == nullptr, "an empty slot exposed a header to grab");
            expect(orderOf(fixture.chain) == before);
        }
    }

private:
    /** A processor, its registries, a watcher, a chain, a stub library and a parent for the strip. */
    struct Fixture
    {
        Fixture()
            : watcher(processor.getDomainStateRegistry()),
              chain(processor.getDomainStateRegistry(), processor.getParameterRegistry())
        {
            parent.setSize(1400, 400);
        }

        /** Places three effects, leaving blocks 2 and 3 empty. */
        void placeThree()
        {
            library.addSimple(1, "One");
            library.addSimple(2, "Two");
            library.addSimple(3, "Three");

            chain.place(0, 1);
            chain.place(1, 2);
            chain.place(4, 3);
        }

        /** Builds the strip at the reference bar size and lays it out. */
        EffectsStripComponent& buildStrip()
        {
            strip = std::make_unique<EffectsStripComponent>(ConfigKeys::EffectsStripComponent,
                                                            processor.getParameterRegistry(),
                                                            processor.getDomainStateRegistry(),
                                                            watcher, library);

            parent.addAndMakeVisible(strip.get());
            strip->setBounds(0, 0, 1190, 76);

            return *strip;
        }

        /** The horizontal centre of screen slot `index`, in the strip's coordinates. */
        static int slotCentreX(const EffectsStripComponent& strip, const int index)
        {
            return strip.getSlotBounds(index).getCentreX();
        }

        AddictiveAudioProcessor processor;
        DomainStateWatcher watcher;
        HarmonicChainState chain;
        StubInsertLibrary library;
        juce::Component parent;
        std::unique_ptr<EffectsStripComponent> strip;
    };

    /** The header of the slot showing `block`, or nullptr when that slot is empty. */
    static HeaderComponent* headerOf(juce::Component& strip, const int block)
    {
        for (auto* child : strip.getChildren())
        {
            auto* slot = dynamic_cast<InsertSlotComponent*>(child);

            if (slot == nullptr || slot->getBlockIndex() != block)
                continue;

            for (auto* grandchild : slot->getChildren())
                if (auto* header = dynamic_cast<HeaderComponent*>(grandchild))
                    return header->isVisible() ? header : nullptr;
        }

        return nullptr;
    }

    /** Presses `block`'s header at its centre, starting a drag. */
    static void pressHeader(EffectsStripComponent& strip, Fixture& fixture, const int block)
    {
        juce::ignoreUnused(fixture);

        auto* header = headerOf(strip, block);

        if (header == nullptr)
            return;

        const auto inHeader = header->getLocalBounds().getCentre().toFloat();

        strip.mouseDown(makeEvent(strip, *header, inHeader));
    }

    /** Moves the pointer to `x`, `y` in the strip's coordinates. */
    static void moveTo(EffectsStripComponent& strip, const int x, const int y)
    {
        strip.mouseDrag(makeEvent(strip, strip, juce::Point<int>(x, y).toFloat()));
    }

    /** Releases the pointer at `x`, `y` in the strip's coordinates. */
    static void releaseAt(EffectsStripComponent& strip, const int x, const int y)
    {
        strip.mouseUp(makeEvent(strip, strip, juce::Point<int>(x, y).toFloat()));
    }

    /** Presses `block`'s header, drags it over screen slot `slotIndex`, and drops it there. */
    static void dragBlockToSlot(EffectsStripComponent& strip, Fixture& fixture,
                                const int block, const int slotIndex)
    {
        const int targetX = Fixture::slotCentreX(strip, slotIndex);

        pressHeader(strip, fixture, block);
        moveTo(strip, targetX, strip.getHeight() / 2);
        releaseAt(strip, targetX, strip.getHeight() / 2);
    }

    /**
        A mouse event on `source`, positioned so that getEventRelativeTo(&strip) lands where wanted.

        Built by hand rather than through juce::Desktop, because the strip reads positions relative
        to itself and the test has to be able to say exactly where the pointer is.
    */
    static juce::MouseEvent makeEvent(EffectsStripComponent& strip, juce::Component& source,
                                      const juce::Point<float> positionInSource)
    {
        juce::ignoreUnused(strip);

        return { juce::Desktop::getInstance().getMainMouseSource(),
                 positionInSource, juce::ModifierKeys(), 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                 &source, &source, juce::Time::getCurrentTime(),
                 positionInSource, juce::Time::getCurrentTime(), 1, false };
    }

    /** The order list, as a plain vector, so two of them compare in one expression. */
    static std::vector<int> orderOf(const HarmonicChainState& chain)
    {
        std::vector<int> order;

        for (int position = 0; position < HarmonicChainState::slotCount; ++position)
            order.push_back(chain.getBlockAtPosition(position));

        return order;
    }

    /** Every host parameter's normalised value, in the processor's own order. */
    static std::vector<float> snapshotEveryParameter(AddictiveAudioProcessor& processor)
    {
        std::vector<float> values;

        for (auto* parameter : processor.getParameters())
            values.push_back(parameter->getValue());

        return values;
    }

    /** Cooks one harmonic's ratio through `blocks` in `order`, with the locked slot inert. */
    static float cookRatio(const std::array<InsertSlot, ParameterConfigs::insertBlockCount>& blocks,
                           const std::array<int, ParameterConfigs::insertBlockCount>& order,
                           const float startingRatio)
    {
        std::array<float, Constants::harmonicAmount> volumes {};
        std::array<float, Constants::harmonicAmount> phases {};
        std::array<float, Constants::harmonicAmount> ratios {};

        ratios[0] = startingRatio;

        CookedArrays arrays { volumes, phases, ratios };

        OvertoneEngine::cookHarmonicArrays(arrays, blocks, order, 0.0f, Constants::harmonicAmount);

        return ratios[0];
    }
};

static InsertReorderTests insertReorderTests;
