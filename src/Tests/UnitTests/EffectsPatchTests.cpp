/*
  ==============================================================================

    EffectsPatchTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Parameters/EffectConfigs.h"
#include "Effects/Patch/EffectsPatch.h"
#include "PluginProcessor.h"

//==============================================================================
/**
    The effects patch's state machine: which slot an instance lands in, which connections are
    refused and why, which cable slot a cable takes, and that the whole patch survives a save.

    Every case builds its own processor, so no case sees another's patch.
*/
class EffectsPatchTests : public juce::UnitTest
{
public:
    EffectsPatchTests() : juce::UnitTest("Effects patch", "Core") {}

    void runTest() override
    {
        using Node = EffectsPatch::NodeRef;
        using Result = EffectsPatch::ConnectResult;

        beginTest("A fresh patch holds Audio In, Audio Out and one cable between them");
        {
            AddictiveAudioProcessor processor;
            auto& patch = processor.getEffectsPatch();

            expect(patch.isOccupied(EffectConfigs::audioInSlot(0)));
            expect(patch.isOccupied(EffectConfigs::audioOutSlot()));
            expectEquals(patch.getCableCount(), 1);

            const auto cable = patch.getCable(0);
            expect(cable.source == Node { EffectConfigs::audioInSlot(0), 0 });
            expect(cable.destination == Node { EffectConfigs::audioOutSlot(), 0 });

            patch.remove(EffectConfigs::audioInSlot(0));
            patch.remove(EffectConfigs::audioOutSlot());

            expect(patch.isOccupied(EffectConfigs::audioInSlot(0)), "Audio In cannot be removed");
            expect(patch.isOccupied(EffectConfigs::audioOutSlot()), "Audio Out cannot be removed");
        }

        beginTest("A new instance takes the lowest free set and nothing shifts");
        {
            AddictiveAudioProcessor processor;
            auto& patch = processor.getEffectsPatch();

            for (int set = 0; set < 3; ++set)
                expectEquals(patch.add(EffectType::Reverb, {}), EffectConfigs::slotOf(EffectType::Reverb, set));

            patch.remove(EffectConfigs::slotOf(EffectType::Reverb, 1));

            expect(patch.isOccupied(EffectConfigs::slotOf(EffectType::Reverb, 2)), "the third reverb must not shift");
            expectEquals(patch.add(EffectType::Reverb, {}), EffectConfigs::slotOf(EffectType::Reverb, 1));
        }

        beginTest("The ninth instance of a type is refused");
        {
            AddictiveAudioProcessor processor;
            auto& patch = processor.getEffectsPatch();

            for (int set = 0; set < Constants::effectInstanceCap; ++set)
                expect(patch.add(EffectType::Delay, {}) >= 0);

            expectEquals(patch.add(EffectType::Delay, {}), -1);
            expect(! patch.canAdd(EffectType::Delay));
        }

        beginTest("Connect refuses each invalid case with its own reason");
        {
            AddictiveAudioProcessor processor;
            auto& patch = processor.getEffectsPatch();

            const int a = patch.add(EffectType::Filter, {});
            const int b = patch.add(EffectType::Filter, {});
            const int compressor = patch.add(EffectType::Compressor, {});

            expect(patch.canConnect({ EffectConfigs::audioOutSlot(), 0 }, { a, 0 }) == Result::InvalidNode,
                   "Audio Out has no output");
            expect(patch.canConnect({ a, 0 }, { compressor, 2 }) == Result::InvalidNode,
                   "the compressor has two inputs, not three");
            expect(patch.canConnect({ a, 0 }, { a, 0 }) == Result::SameEffect);

            expect(patch.connect({ a, 0 }, { b, 0 }) == Result::Connected);
            expect(patch.canConnect({ a, 0 }, { b, 0 }) == Result::AlreadyConnected);
            expect(patch.canConnect({ b, 0 }, { a, 0 }) == Result::WouldCycle);

            const int destination = patch.add(EffectType::Reverb, {});

            for (int set = 0; set < Constants::effectInstanceCap; ++set)
            {
                const int source = set < 2 ? (set == 0 ? a : b) : patch.add(EffectType::Filter, {});
                expect(patch.connect({ source, 0 }, { destination, 0 }) == Result::Connected);
            }

            const int ninth = patch.add(EffectType::Delay, {});
            expect(patch.canConnect({ ninth, 0 }, { destination, 0 }) == Result::DestinationFull);
        }

        beginTest("Cable slots are lowest-free and freed on disconnect");
        {
            AddictiveAudioProcessor processor;
            auto& patch = processor.getEffectsPatch();

            const int source = patch.add(EffectType::Chorus, {});
            int destinations[3] {};

            for (int index = 0; index < 3; ++index)
            {
                destinations[index] = patch.add(EffectType::Eq, {});
                expect(patch.connect({ source, 0 }, { destinations[index], 0 }) == Result::Connected);
            }

            const auto atSource = patch.getCablesAt({ source, 0 }, true);
            expectEquals((int) atSource.size(), 3);

            for (int index = 0; index < 3; ++index)
                expectEquals(patch.getCable(atSource[(size_t) index]).sourceCable, index);

            patch.disconnect(atSource[1]);
            expect(patch.connect({ source, 0 }, { destinations[1], 0 }) == Result::Connected);

            const auto newest = patch.getCable(patch.getCableCount() - 1);
            expectEquals(newest.sourceCable, 1, "the freed cable slot is taken again");
        }

        beginTest("Solo is exclusive");
        {
            AddictiveAudioProcessor processor;
            auto& patch = processor.getEffectsPatch();

            const int a = patch.add(EffectType::Distortion, {});
            patch.connect({ EffectConfigs::audioInSlot(0), 0 }, { a, 0 });

            patch.setSoloed(0, true);
            patch.setSoloed(1, true);

            expect(! patch.isSoloed(0));
            expect(patch.isSoloed(1));
        }

        beginTest("Removing an instance resets what it owned");
        {
            AddictiveAudioProcessor processor;
            auto& patch = processor.getEffectsPatch();

            const int slot = patch.add(EffectType::Delay, {});
            patch.setMode(slot, (int) DelayMode::PingPong);
            patch.setOption(slot, (int) DelayTimeMode::Synced);
            patch.setBypassed(slot, true);
            patch.connect({ EffectConfigs::audioInSlot(0), 0 }, { slot, 0 });
            patch.connect({ slot, 0 }, { EffectConfigs::audioOutSlot(), 0 });

            patch.remove(slot);

            expect(! patch.isOccupied(slot));
            expectEquals(patch.getCableCount(), 1, "only the fresh patch's own cable remains");
            expectEquals(patch.getMode(slot), (int) DelayMode::Stereo);
            expectEquals(patch.getOption(slot), (int) DelayTimeMode::Milliseconds);
            expect(! patch.isBypassed(slot));
        }

        beginTest("A disconnected cable is reported, including each one a removal drops");
        {
            // The reported bug: a cable's modulation outlived the cable, so the patch has to say which one went.
            AddictiveAudioProcessor processor;
            auto& patch = processor.getEffectsPatch();

            std::vector<EffectsPatch::Cable> reported;
            patch.onCableDisconnected = [&reported](const EffectsPatch::Cable& cable) { reported.push_back(cable); };

            const int slot = patch.add(EffectType::Delay, {});
            patch.connect({ EffectConfigs::audioInSlot(0), 0 }, { slot, 0 });
            patch.connect({ slot, 0 }, { EffectConfigs::audioOutSlot(), 0 });

            const auto first = patch.getCable(patch.getCableCount() - 1);
            patch.disconnect(patch.getCableCount() - 1);

            expectEquals((int) reported.size(), 1);
            expect(reported.front() == first, "disconnect() reported a different cable");

            reported.clear();
            patch.remove(slot);

            expectEquals((int) reported.size(), 1, "remove() should report its one remaining cable");
        }

        beginTest("A distortion's DC Filter starts on and resets to on");
        {
            AddictiveAudioProcessor processor;
            auto& patch = processor.getEffectsPatch();

            const int slot = patch.add(EffectType::Distortion, {});
            expect(patch.isDcFilterOn(slot));

            patch.setDcFilterOn(slot, false);
            expect(! patch.isDcFilterOn(slot));

            patch.remove(slot);
            expectEquals(patch.add(EffectType::Distortion, {}), slot);
            expect(patch.isDcFilterOn(slot));
        }

        beginTest("A distortion's Pre and Post Filter start on and reset to on");
        {
            AddictiveAudioProcessor processor;
            auto& patch = processor.getEffectsPatch();

            const int slot = patch.add(EffectType::Distortion, {});
            expect(patch.isPreFilterOn(slot));
            expect(patch.isPostFilterOn(slot));

            patch.setPreFilterOn(slot, false);
            patch.setPostFilterOn(slot, false);
            expect(! patch.isPreFilterOn(slot));
            expect(! patch.isPostFilterOn(slot));

            patch.remove(slot);
            expectEquals(patch.add(EffectType::Distortion, {}), slot);
            expect(patch.isPreFilterOn(slot));
            expect(patch.isPostFilterOn(slot));
        }

        beginTest("A patch survives a serialization round trip");
        {
            AddictiveAudioProcessor original;
            auto& patch = original.getEffectsPatch();

            const int reverb = patch.add(EffectType::Reverb, { 10.0f, 20.0f });
            const int eq = patch.add(EffectType::Eq, { -30.0f, 40.0f });
            const int compressor = patch.add(EffectType::Compressor, { 50.0f, -60.0f });

            patch.connect({ EffectConfigs::audioInSlot(0), 0 }, { reverb, 0 });
            patch.connect({ reverb, 0 }, { eq, 0 });
            patch.connect({ eq, 0 }, { compressor, 1 });
            patch.setMuted(1, true);
            patch.setSoloed(2, true);
            patch.setEqBand(eq, 3, EffectConfigs::eqBandEnabledLane, 1);
            patch.setView({ 12.0f, -34.0f }, 1.5f);

            juce::ValueTree tree ("State");
            original.getDomainStateRegistry().writeInto(tree);

            AddictiveAudioProcessor restored;
            expect(restored.getDomainStateRegistry().readFrom(tree).ok());
            auto& copy = restored.getEffectsPatch();

            expect(copy.getOccupiedSlots() == patch.getOccupiedSlots());

            for (const int slot : patch.getOccupiedSlots())
            {
                expect(copy.getPosition(slot) == patch.getPosition(slot));
                expectEquals(copy.getMode(slot), patch.getMode(slot));
                expectEquals(copy.getOption(slot), patch.getOption(slot));
                expect(copy.isBypassed(slot) == patch.isBypassed(slot));
            }

            expectEquals(copy.getCableCount(), patch.getCableCount());

            for (int index = 0; index < patch.getCableCount(); ++index)
            {
                expect(copy.getCable(index) == patch.getCable(index));
                expect(copy.isMuted(index) == patch.isMuted(index));
                expect(copy.isSoloed(index) == patch.isSoloed(index));
            }

            expectEquals(copy.getEqBand(eq, 3, EffectConfigs::eqBandEnabledLane), 1);
            expect(copy.getViewPan() == patch.getViewPan());
            expectEquals(copy.getViewZoom(), patch.getViewZoom());
        }
    }
};

static EffectsPatchTests effectsPatchTests;
