/*
  ==============================================================================

    DomainStateWatcher.cpp
    Created: 27 Aug 2026 7:37:11pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "DomainStateWatcher.h"

//==============================================================================

DomainStateWatcher::DomainStateWatcher(const DomainStateRegistry& registryToWatch)
    : registry(registryToWatch)
{
    startTimer(baseIntervalMs);
}

DomainStateWatcher::~DomainStateWatcher()
{
    stopTimer();
}

void DomainStateWatcher::watch(const void* owner, DomainStateRegistry::Handle handle, int rateDivisor,
                               ChangedCallback onChanged)
{
    // A watch that can never fire is dropped at registration rather than carried and skipped every
    // tick: an invalid handle here means a caller resolved an ID that was never declared, and keeping
    // the registration would hide that behind a control that simply never updates.
    if (! handle.isValid() || ! onChanged)
        return;

    Watch entry;

    entry.owner = owner;
    entry.handle = handle;
    entry.rateDivisor = juce::jmax(1, rateDivisor);
    entry.onChanged = std::move(onChanged);

    // Seeded with what the entry reads now, so the first poll compares against the state the caller
    // has already painted. Starting at 0 would fire once on any entry that had ever been written --
    // including every entry, after a preset load.
    entry.lastSeenVersion = registry.getVersion(handle);

    watches.push_back(std::move(entry));
}

void DomainStateWatcher::watchTick(const void* owner, const int rateDivisor, ChangedCallback onTick)
{
    if (! onTick)
        return;

    Watch entry;

    entry.owner = owner;
    entry.rateDivisor = juce::jmax(1, rateDivisor);
    entry.onChanged = std::move(onTick);
    entry.everyTick = true;

    // No handle and no seeded version: there is no entry to compare against, which is the whole
    // point of this registration kind.
    watches.push_back(std::move(entry));
}

void DomainStateWatcher::unwatchAll(const void* owner)
{
    // Emptied in place while a poll is walking the vector, and compacted when it finishes. Erasing
    // here would invalidate the walk, and the case that reaches it is the ordinary one: a callback
    // that destroys a component whose destructor unwatches.
    if (polling)
    {
        for (auto& watch : watches)
            if (watch.owner == owner)
                watch.onChanged = nullptr;

        return;
    }

    std::erase_if(watches, [owner](const Watch& watch) { return watch.owner == owner; });
}

void DomainStateWatcher::compact()
{
    std::erase_if(watches, [](const Watch& watch) { return ! watch.onChanged; });
}

namespace
{
    /**
        Invokes `callback` off a stack copy.

        Destroying a std::function while its own body is executing is undefined behaviour, and a
        callback here is allowed to register a watch -- which can reallocate the vector the original
        lives in. The same guard BaseInteractiveComponent puts around its own click handler, for the
        same reason.

        @param callback the watch's callback. An empty one does nothing.
    */
    void fire(const DomainStateWatcher::ChangedCallback& callback)
    {
        auto copy = callback;

        if (copy)
            copy();
    }
}

void DomainStateWatcher::timerCallback()
{
    ++tickCounter;

    // By INDEX over the count this tick started with, not by iterator over the whole vector: a
    // callback may register a watch, which can reallocate, and may remove one, which empties it in
    // place. A watch added mid-tick waits for the next one, which is what stops a callback that
    // registers unconditionally from firing itself immediately.
    const int count = (int) watches.size();

    polling = true;

    for (int index = 0; index < count; ++index)
    {
        auto& watch = watches[(size_t) index];

        // Emptied by an unwatchAll() from an earlier callback in this same tick, which means its
        // owner is gone. Firing it is exactly what must not happen.
        if (! watch.onChanged)
            continue;

        // The divisor gates the version READ, not just the callback. A skipped tick leaves
        // lastSeenVersion alone, so a change arriving between two gate ticks is still there to be
        // found at the next one -- it is coalesced, never dropped. Updating on a skipped tick would
        // absorb the change silently and a divisor above 1 would deliver almost nothing.
        if (tickCounter % watch.rateDivisor != 0)
            continue;

        // Before the version read, not after: a tick registrant has no entry, so getVersion() would
        // be asked about an invalid handle and would answer the same number forever.
        if (watch.everyTick)
        {
            fire(watch.onChanged);

            continue;
        }

        const auto currentVersion = registry.getVersion(watch.handle);

        // Inequality, never ordering: the counter wraps, and a wrap is just another change.
        if (currentVersion == watch.lastSeenVersion)
            continue;

        watch.lastSeenVersion = currentVersion;

        fire(watch.onChanged);
    }

    polling = false;

    compact();
}
