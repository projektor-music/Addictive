/*
  ==============================================================================

    DomainStateWatcherTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/ParameterScope.h"
#include "Core/Parameters/DomainStateWatcher.h"

//==============================================================================

/**
    Covers the watcher's delivery rules: when a callback fires, when it does not, and what a rate
    divisor changes.

    Every test drives timerCallback() by hand rather than waiting on the real timer. That is the only
    way to assert "fired exactly once" at all -- a test that slept would be asserting against the wall
    clock, and would either be flaky or take seconds per case. It is also why timerCallback() is
    public: there is nothing else on this class that advances a tick.

    Deliberately not covered: that the constructor actually starts a real timer. A unit test host has no
    running message loop to tick one, so that would exercise the harness rather than this class.
*/
class DomainStateWatcherTests : public juce::UnitTest
{
public:
    DomainStateWatcherTests() : juce::UnitTest("DomainStateWatcher", "Core") {}

    void runTest() override
    {
        beginTest("a changed entry fires exactly once, on the tick after the change");
        {
            DomainStateRegistry registry;
            DomainStateWatcher watcher { registry };

            const auto mute = registry.resolve(DomainStateConfigs::oscMuteID);

            int fired = 0;
            watcher.watch(this, mute, 1, [&fired] { ++fired; });

            registry.set(mute, 0, 1.0f);

            watcher.timerCallback();
            expectEquals(fired, 1);

            // The version has been consumed. Polling again without another write must find nothing.
            watcher.timerCallback();
            watcher.timerCallback();
            expectEquals(fired, 1, "one change must not keep firing");
        }

        beginTest("registration does not fire, and neither does an untouched entry");
        {
            DomainStateRegistry registry;
            DomainStateWatcher watcher { registry };

            const auto mute = registry.resolve(DomainStateConfigs::oscMuteID);

            // Written BEFORE the watch is registered: the watcher seeds itself from the entry's
            // current version, so pre-existing state is state the consumer is assumed to have painted.
            registry.set(mute, 0, 1.0f);

            int fired = 0;
            watcher.watch(this, mute, 1, [&fired] { ++fired; });

            for (int tick = 0; tick < 8; ++tick)
                watcher.timerCallback();

            expectEquals(fired, 0);
        }

        beginTest("a write that lands on the value already there still fires");
        {
            // The registry bumps a version on every write, changed or not, and the watcher must not
            // second-guess that -- "nothing happened" and "it was set back" are different events.
            DomainStateRegistry registry;
            DomainStateWatcher watcher { registry };

            const auto mute = registry.resolve(DomainStateConfigs::oscMuteID);

            int fired = 0;
            watcher.watch(this, mute, 1, [&fired] { ++fired; });

            registry.set(mute, 0, 0.0f);
            watcher.timerCallback();

            expectEquals(fired, 1);
        }

        beginTest("one entry's change does not wake a watch on another");
        {
            DomainStateRegistry registry;
            DomainStateWatcher watcher { registry };

            const auto mute = registry.resolve(DomainStateConfigs::oscMuteID);
            const auto polarity = registry.resolve(DomainStateConfigs::oscPolarityID);

            int muteFired = 0;
            int polarityFired = 0;

            watcher.watch(this, mute, 1, [&muteFired] { ++muteFired; });
            watcher.watch(this, polarity, 1, [&polarityFired] { ++polarityFired; });

            registry.set(mute, 0, 1.0f);
            watcher.timerCallback();

            expectEquals(muteFired, 1);
            expectEquals(polarityFired, 0);
        }

        beginTest("a divisor of 4 delivers on every fourth tick at most");
        {
            DomainStateRegistry registry;
            DomainStateWatcher watcher { registry };

            const auto mute = registry.resolve(DomainStateConfigs::oscMuteID);

            int fired = 0;
            watcher.watch(this, mute, 4, [&fired] { ++fired; });

            registry.set(mute, 0, 1.0f);

            // Ticks 1..3 are skipped entirely -- the version is not even read, which is the work the
            // divisor exists to save.
            watcher.timerCallback();
            watcher.timerCallback();
            watcher.timerCallback();
            expectEquals(fired, 0, "a gated watch must not fire before its tick comes round");

            watcher.timerCallback();
            expectEquals(fired, 1, "tick 4 opens the gate");
        }

        beginTest("a change between two gate ticks is coalesced, never dropped");
        {
            // The rule the divisor turns on: a skipped tick leaves lastSeenVersion alone, so a change
            // arriving on tick 1 is still waiting to be found on tick 4. Reading the version on every
            // tick would absorb it silently, and a divisor above 1 would then deliver almost nothing.
            DomainStateRegistry registry;
            DomainStateWatcher watcher { registry };

            const auto mute = registry.resolve(DomainStateConfigs::oscMuteID);

            int fired = 0;
            watcher.watch(this, mute, 4, [&fired] { ++fired; });

            registry.set(mute, 0, 1.0f);
            watcher.timerCallback();

            // Three more writes inside the same window collapse into the one delivery below.
            registry.set(mute, 0, 0.0f);
            watcher.timerCallback();
            registry.set(mute, 0, 1.0f);
            watcher.timerCallback();
            registry.set(mute, 0, 0.0f);

            expectEquals(fired, 0);

            watcher.timerCallback();
            expectEquals(fired, 1, "four writes in one window are one callback, not none and not four");
        }

        beginTest("a divisor below 1 is clamped rather than dividing by zero");
        {
            DomainStateRegistry registry;
            DomainStateWatcher watcher { registry };

            const auto mute = registry.resolve(DomainStateConfigs::oscMuteID);

            int fired = 0;
            watcher.watch(this, mute, 0, [&fired] { ++fired; });

            registry.set(mute, 0, 1.0f);
            watcher.timerCallback();

            expectEquals(fired, 1);
        }

        beginTest("unwatchAll stops delivery, and only for the owner named");
        {
            DomainStateRegistry registry;
            DomainStateWatcher watcher { registry };

            const auto mute = registry.resolve(DomainStateConfigs::oscMuteID);

            int mineFired = 0;
            int theirsFired = 0;

            // Two distinct addresses standing in for two components. Neither is ever dereferenced.
            int otherOwner = 0;

            watcher.watch(this, mute, 1, [&mineFired] { ++mineFired; });
            watcher.watch(&otherOwner, mute, 1, [&theirsFired] { ++theirsFired; });

            watcher.unwatchAll(this);

            registry.set(mute, 0, 1.0f);
            watcher.timerCallback();

            expectEquals(mineFired, 0);
            expectEquals(theirsFired, 1, "unwatchAll must not take another owner's watches with it");

            // An owner with nothing registered is a normal call, not a precondition violation.
            watcher.unwatchAll(this);
        }

        beginTest("an invalid handle or an empty callback registers nothing");
        {
            DomainStateRegistry registry;
            DomainStateWatcher watcher { registry };

            const DomainStateRegistry::Handle nowhere;
            const auto mute = registry.resolve(DomainStateConfigs::oscMuteID);

            int fired = 0;
            watcher.watch(this, nowhere, 1, [&fired] { ++fired; });
            watcher.watch(this, mute, 1, {});

            registry.set(mute, 0, 1.0f);

            // Must not fire and, more to the point, must not fault on the empty function.
            watcher.timerCallback();

            expectEquals(fired, 0);
        }

        beginTest("a preset-load-sized burst of writes is one callback, not one per element");
        {
            // Why the layer polls at all: 512 writes cost the writer nothing here, and the UI is told
            // once. A listener marshalling to the message thread would have been 512 heap allocations.
            DomainStateRegistry registry {{
                { ParameterScope::Oscillator1, "burst", DomainStateRegistry::Kind::Float, 512, 1, 0.0f,
                  1.0f, nullptr }
            }};

            DomainStateWatcher watcher { registry };

            const auto burst = registry.resolve("burst");

            int fired = 0;
            watcher.watch(this, burst, 1, [&fired] { ++fired; });

            for (int element = 0; element < 512; ++element)
                registry.set(burst, element, 0.5f);

            watcher.timerCallback();

            expectEquals(fired, 1);
        }

        beginTest("a callback may unwatch itself and register another, mid-tick");
        {
            // The re-entrancy the parameter popup's modulator list needs: its rows are rebuilt
            // inside the assignment entry's own callback, and each row drops a watch in its
            // destructor. Forbidden until 2026-09-13, supported since.
            DomainStateRegistry registry {{
                { ParameterScope::Oscillator1, "entry", DomainStateRegistry::Kind::Float, 1, 1, 0.0f,
                  1.0f, nullptr }
            }};

            DomainStateWatcher watcher { registry };

            const auto entry = registry.resolve("entry");

            int outer = 0;
            int inner = 0;

            // Registered FIRST, exactly as the popup's own watch is registered before the rows it
            // then builds -- which is what puts the drop ahead of the dropped watch in the walk.
            watcher.watch(this, entry, 1, [&]
            {
                ++outer;

                watcher.unwatchAll(&inner);

                // Registered from inside the walk, which can reallocate the vector the walk is over.
                watcher.watch(&outer, entry, 1, [] {});
            });

            // The owner the callback above drops, standing in for a row the rebuild destroys.
            watcher.watch(&inner, entry, 1, [&inner] { ++inner; });

            registry.set(entry, 0, 0.5f);
            watcher.timerCallback();

            expectEquals(outer, 1, "the outer callback did not fire");
            expectEquals(inner, 0, "a watch dropped mid-tick was fired anyway");

            registry.set(entry, 0, 0.75f);
            watcher.timerCallback();

            expectEquals(outer, 2, "the outer callback stopped firing after a re-entrant tick");
            expectEquals(inner, 0, "a dropped watch came back");

            watcher.unwatchAll(this);
            watcher.unwatchAll(&outer);
        }

        beginTest("a tick registrant fires with no entry behind it, and unwatchAll stops it");
        {
            // The registration kind the on-control modulation marker needs: what it follows is a
            // value the audio thread publishes, which has no version counter to compare against.
            DomainStateRegistry registry {{
                { ParameterScope::Oscillator1, "unused", DomainStateRegistry::Kind::Float, 1, 1, 0.0f,
                  1.0f, nullptr }
            }};

            DomainStateWatcher watcher { registry };

            int ticks = 0;
            watcher.watchTick(this, 1, [&ticks] { ++ticks; });

            watcher.timerCallback();
            watcher.timerCallback();

            expectEquals(ticks, 2, "a tick registrant did not fire on every tick");

            watcher.unwatchAll(this);
            watcher.timerCallback();

            expectEquals(ticks, 2, "unwatchAll did not stop a tick registrant");
        }

        beginTest("a tick registrant honours its divisor, and an empty callback registers nothing");
        {
            DomainStateRegistry registry {{
                { ParameterScope::Oscillator1, "unused", DomainStateRegistry::Kind::Float, 1, 1, 0.0f,
                  1.0f, nullptr }
            }};

            DomainStateWatcher watcher { registry };

            int ticks = 0;
            watcher.watchTick(this, 4, [&ticks] { ++ticks; });
            watcher.watchTick(&ticks, 1, {});

            for (int tick = 0; tick < 8; ++tick)
                watcher.timerCallback();

            expectEquals(ticks, 2, "a divisor of 4 did not deliver on every fourth tick");
        }
    }
};

static DomainStateWatcherTests domainStateWatcherTests;
