/*
  ==============================================================================

    DomainStateWatcher.h
    Created: 27 Aug 2026 7:37:11pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "DomainStateRegistry.h"

#include <cstdint>
#include <functional>
#include <vector>

//==============================================================================
/**
    Turns the registry's per-entry version counters into message-thread callbacks, so a component can
    redraw when domain state changes without the writer knowing the component exists.

    This is a poller, not a listener list, and that is the whole design. A push notification would have
    to marshal to the message thread from whichever thread wrote, and MessageManager::callAsync
    heap-allocates once per call -- so once a modulation path writes domain state from the audio thread,
    a marshalling listener becomes a real-time violation per value per tick. Polling moves that cost off
    the write path entirely, and coalesces a 512-value preset load into a single refresh. Repainting
    cannot substitute for the timer either: JUCE only calls paint() when something invalidates it, so a
    version check inside paint() would never fire without something to trigger it.

    Threading: message thread only, in every direction. Registration, removal and every callback all
    happen there, which is why an implementer of a callback needs no SafePointer and no marshalling of
    its own -- removing exactly that boilerplate is what this class is for.

    Ownership & lifetime: the editor owns one, so a closed or headless plugin instance runs no timer at
    all. It holds a reference to the registry, which the processor owns and which therefore outlives it.
    Watches are keyed by an owner pointer that is never dereferenced, so a registrant only has to call
    unwatchAll() from its own destructor.

    **A callback MAY register and remove watches, including its own.** That was forbidden until
    2026-09-13, when the parameter popup's modulator list became the first consumer that genuinely
    has to: its rows are rebuilt inside the assignment entry's own callback, and each row holds a
    watch it drops in its destructor. The poll is written for it -- it walks by index over the count
    it started with, so a watch added mid-tick waits for the next one, and a watch removed mid-tick
    is emptied in place and compacted afterwards rather than erased out from under the walk. A
    callback removed by an earlier callback in the same tick is therefore not called, which is the
    behaviour a destroyed owner needs.

    Deliberately not handled: coalescing across entries -- two entries changing in the same tick
    produce two callbacks, because nothing yet has a reason to treat them as one event.
*/
class DomainStateWatcher  : private juce::Timer
{
public:
    /** What a watch calls when its entry has changed. Message thread; takes and returns nothing,
        because a consumer reads the registry itself rather than being handed a value that may
        already be stale by the time it runs. */
    using ChangedCallback = std::function<void()>;

    /**
        Starts the timer immediately -- an instance that exists is an instance that is polling.

        @param registryToWatch read for version counters only, never written. Must outlive this watcher.
    */
    explicit DomainStateWatcher(const DomainStateRegistry& registryToWatch);

    /** Stops the timer. Any watch still registered is dropped without being called. */
    ~DomainStateWatcher() override;

    /**
        Registers `onChanged` to be called whenever `handle`'s entry changes.

        Message thread only. The callback is invoked on the message thread too, so an implementer needs
        no SafePointer and no marshalling.

        Registering the same owner more than once adds a watch rather than replacing one, which is what
        lets a component with several controls watch several entries under one key.

        @param owner       identifies the registrant for unwatchAll(); typically `this`. Stored and
                           compared, never dereferenced, so it may dangle without consequence between
                           the owner's destruction and its unwatchAll() -- though it must not still be
                           registered by the time another object reuses the address.
        @param handle      the entry to watch. An invalid handle registers nothing.
        @param rateDivisor 1 checks every tick (~60 Hz); 4 checks every fourth (~15 Hz). Clamped up to 1.
                           It gates the version check itself, not just the callback, so changes arriving
                           between two checks coalesce into one call rather than being lost -- the cost
                           of raising it is latency, up to rateDivisor ticks, and nothing else.
        @param onChanged   called when the version differs from the one seen at the previous check.
                           Never called on registration -- the entry's current version is taken as the
                           starting point, because a consumer paints its initial state itself. An empty
                           function registers nothing.
    */
    void watch(const void* owner, DomainStateRegistry::Handle handle, int rateDivisor,
               ChangedCallback onChanged);

    /**
        Calls `onTick` on the shared timer, with no entry behind it.

        Exists for a consumer whose source of change is not a registry entry -- the on-control
        modulation marker follows a value the audio thread publishes, which has no version counter.
        It rides the one poller rather than starting a second timer, which is the rule this class
        exists to keep.

        Unregistered by unwatchAll() exactly like an entry watch, so a registrant makes one call in
        its destructor whichever kind it holds.

        @param owner       identifies the registrant for unwatchAll(); typically `this`. Stored and
                           compared, never dereferenced, exactly as in watch().
        @param rateDivisor 1 checks every tick (~60 Hz); 4 every fourth. Clamped up to 1.
        @param onTick      called on the message thread, unconditionally, on every tick the divisor
                           lets through -- there is nothing to compare, so this fires where an entry
                           watch would first ask whether anything changed. An empty function
                           registers nothing.
    */
    void watchTick(const void* owner, int rateDivisor, ChangedCallback onTick);

    /** Removes every watch registered under `owner`. Call it from the owner's destructor. */
    void unwatchAll(const void* owner);

    /**
        Checks every watch and fires the ones whose entry has changed.

        Public only so a test can drive a deterministic tick instead of waiting on a real timer; nothing
        in the plugin calls it by hand. Each call advances the tick counter that the rate divisors are
        measured against, so calling it out of band shifts every divisor's phase.

        A callback must not register or remove a watch: this walks the vector both live in.
    */
    void timerCallback() override;

private:
    /** One registration. Its lastSeenVersion is what makes the poll a comparison rather than a diff. */
    struct Watch
    {
        const void* owner = nullptr;
        DomainStateRegistry::Handle handle;
        int rateDivisor = 1;
        std::uint32_t lastSeenVersion = 0;
        ChangedCallback onChanged;

        // What distinguishes a tick registrant from an entry one. A flag rather than an invalid
        // handle standing in for it: an invalid handle already means "a caller resolved an ID that
        // does not exist", which watch() drops on purpose, and one sentinel cannot mean both.
        bool everyTick = false;
    };

    /** Drops every watch whose callback was emptied by an unwatchAll() during a poll. */
    void compact();

    const DomainStateRegistry& registry;
    std::vector<Watch> watches;
    int tickCounter = 0;

    // Whether a poll is currently walking `watches`. What it changes is unwatchAll(), which empties
    // a watch in place while this is set rather than erasing it -- erasing mid-walk is what would
    // invalidate the walk, and a callback destroying its own owner is now a supported thing to do.
    bool polling = false;

    // ~60 Hz. A slow consumer raises its own divisor rather than this being lowered, so that one
    // sluggish watcher cannot make every other one sluggish too.
    static constexpr int baseIntervalMs = 16;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DomainStateWatcher)
};
