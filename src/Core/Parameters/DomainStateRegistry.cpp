/*
  ==============================================================================

    DomainStateRegistry.cpp
    Created: 26 Aug 2026 9:06:56pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "DomainStateRegistry.h"

//==============================================================================

DomainStateRegistry::DomainStateRegistry()
{
    build(DomainStateConfigs::createEntryDeclarations());
}

DomainStateRegistry::DomainStateRegistry(std::vector<EntryDeclaration> declarations)
{
    build(declarations);
}

void DomainStateRegistry::build(const std::vector<EntryDeclaration>& declarations)
{
    entries.reserve(declarations.size());

    for (const auto& declaration : declarations)
    {
        auto entry = std::make_unique<Entry>();

        entry->id = declaration.id;
        entry->kind = declaration.kind;

        // Clamped up rather than rejected: an entry of zero elements would be a handle that resolves
        // and then answers nothing, which is harder to notice than a scalar that is obviously wrong.
        entry->elementCount = juce::jmax(1, declaration.elementCount);
        entry->stride = juce::jmax(1, declaration.stride);

        entry->rangeMin = juce::jmin(declaration.rangeMin, declaration.rangeMax);
        entry->rangeMax = juce::jmax(declaration.rangeMin, declaration.rangeMax);

        const auto floatCount = (size_t) entry->elementCount * (size_t) entry->stride;

        entry->defaults.resize(floatCount, 0.0f);

        // The generator runs exactly once per float, here and nowhere else. Everything downstream --
        // construction, resetToDefault(), every tolerance rule a preset load applies -- reads the
        // materialised array instead, so a reset costs a copy rather than elementCount indirect calls.
        if (declaration.defaultGenerator != nullptr)
            for (int element = 0; element < entry->elementCount; ++element)
                for (int lane = 0; lane < entry->stride; ++lane)
                    entry->defaults[(size_t) (element * entry->stride + lane)]
                        = juce::jlimit(entry->rangeMin, entry->rangeMax,
                                       declaration.defaultGenerator(element, lane));

        // Constructed at the final size rather than resized: std::atomic is neither copyable nor
        // movable, so this vector can never reallocate, and sizing it once is the only way it gets a
        // size at all.
        entry->values = std::vector<std::atomic<float>>(floatCount);

        for (size_t i = 0; i < floatCount; ++i)
            entry->values[i].store(entry->defaults[i], std::memory_order_relaxed);

        entry->activeCount.store(entry->elementCount, std::memory_order_relaxed);

        // First ID wins. A duplicate stays in the entry vector so the layout's own indices are never
        // silently renumbered; it is simply unreachable, which a layout test would catch as a handle
        // pointing at the wrong shape.
        idToIndex.emplace(entry->id, (int) entries.size());

        entries.push_back(std::move(entry));
    }
}

DomainStateRegistry::Handle DomainStateRegistry::resolve(const juce::String& id) const
{
    const auto found = idToIndex.find(id);

    if (found == idToIndex.end())
        return {};

    return Handle(found->second);
}

DomainStateRegistry::Entry* DomainStateRegistry::entryFor(Handle handle) const noexcept
{
    if (! handle.isValid() || handle.index >= (int) entries.size())
        return nullptr;

    return entries[(size_t) handle.index].get();
}

//==============================================================================

float DomainStateRegistry::get(Handle handle, int element, int lane) const noexcept
{
    auto* entry = entryFor(handle);

    if (entry == nullptr)
        return 0.0f;

    if (! juce::isPositiveAndBelow(element, entry->elementCount)
        || ! juce::isPositiveAndBelow(lane, entry->stride))
        return 0.0f;

    // Relaxed, paired with the release on the version counter in set(): a reader that has seen a new
    // version is guaranteed to see the values written before it. A reader that has not is reading a
    // value that was legal a moment ago, which is exactly what a poll-based UI and an audio thread
    // both want -- neither has anything useful to do with a torn wait.
    return entry->values[(size_t) (element * entry->stride + lane)].load(std::memory_order_relaxed);
}

int DomainStateRegistry::getElementCount(Handle handle) const noexcept
{
    auto* entry = entryFor(handle);
    return entry != nullptr ? entry->elementCount : 0;
}

int DomainStateRegistry::getStride(Handle handle) const noexcept
{
    auto* entry = entryFor(handle);
    return entry != nullptr ? entry->stride : 0;
}

DomainStateRegistry::Kind DomainStateRegistry::getKind(Handle handle) const noexcept
{
    auto* entry = entryFor(handle);
    return entry != nullptr ? entry->kind : Kind::Float;
}

juce::Range<float> DomainStateRegistry::getRange(Handle handle) const noexcept
{
    auto* entry = entryFor(handle);

    if (entry == nullptr)
        return {};

    return { entry->rangeMin, entry->rangeMax };
}

int DomainStateRegistry::getActiveCount(Handle handle) const noexcept
{
    auto* entry = entryFor(handle);
    return entry != nullptr ? entry->activeCount.load(std::memory_order_relaxed) : 0;
}

std::uint32_t DomainStateRegistry::getVersion(Handle handle) const noexcept
{
    auto* entry = entryFor(handle);

    if (entry == nullptr)
        return 0;

    // Acquire, so everything a writer stored before its release bump is visible to a reader that
    // acted on the new version. This is the one load in the class that is not relaxed, and it is the
    // whole synchronisation story: the version is the fence, the values ride behind it.
    return entry->version.load(std::memory_order_acquire);
}

//==============================================================================

void DomainStateRegistry::set(Handle handle, int element, float plainValue, int lane)
{
    auto* entry = entryFor(handle);

    if (entry == nullptr)
        return;

    if (! juce::isPositiveAndBelow(element, entry->elementCount)
        || ! juce::isPositiveAndBelow(lane, entry->stride))
        return;

    entry->values[(size_t) (element * entry->stride + lane)]
        .store(juce::jlimit(entry->rangeMin, entry->rangeMax, plainValue), std::memory_order_relaxed);

    entry->version.fetch_add(1, std::memory_order_release);
}

void DomainStateRegistry::setActiveCount(Handle handle, int count)
{
    auto* entry = entryFor(handle);

    if (entry == nullptr)
        return;

    entry->activeCount.store(juce::jlimit(0, entry->elementCount, count), std::memory_order_relaxed);
    entry->version.fetch_add(1, std::memory_order_release);
}

void DomainStateRegistry::resetToDefault(Handle handle)
{
    auto* entry = entryFor(handle);

    if (entry == nullptr)
        return;

    for (size_t i = 0; i < entry->defaults.size(); ++i)
        entry->values[i].store(entry->defaults[i], std::memory_order_relaxed);

    entry->activeCount.store(entry->elementCount, std::memory_order_relaxed);

    // One bump for the whole entry, not one per element: a watcher compares a single counter, so a
    // per-element bump would cost 512 atomic RMWs to deliver exactly the one callback this does.
    entry->version.fetch_add(1, std::memory_order_release);
}

void DomainStateRegistry::resetAllToDefault()
{
    for (int index = 0; index < (int) entries.size(); ++index)
        resetToDefault(Handle(index));
}
