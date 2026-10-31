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
        entry->scope = declaration.scope;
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

        // A negative declaration means "all of them", which is what every fixed-length entry wants
        // and what keeps a declaration that says nothing about it behaving exactly as it always did.
        entry->defaultActiveCount = declaration.defaultActiveCount < 0
                                        ? entry->elementCount
                                        : juce::jlimit(0, entry->elementCount, declaration.defaultActiveCount);

        entry->activeCount.store(entry->defaultActiveCount, std::memory_order_relaxed);
        entry->countsAsEdit = declaration.countsAsEdit;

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

const std::atomic<float>* DomainStateRegistry::getRawPointer(Handle handle, int element,
                                                             int lane) const noexcept
{
    auto* entry = entryFor(handle);

    if (entry == nullptr)
        return nullptr;

    if (! juce::isPositiveAndBelow(element, entry->elementCount)
        || ! juce::isPositiveAndBelow(lane, entry->stride))
        return nullptr;

    return &entry->values[(size_t) (element * entry->stride + lane)];
}

float DomainStateRegistry::getDefault(Handle handle, int element, int lane) const noexcept
{
    auto* entry = entryFor(handle);

    if (entry == nullptr)
        return 0.0f;

    if (! juce::isPositiveAndBelow(element, entry->elementCount)
        || ! juce::isPositiveAndBelow(lane, entry->stride))
        return 0.0f;

    // A plain read with no atomic at all: the defaults array is filled once at construction and never
    // written again, so there is nothing here for a concurrent reader to tear against.
    return entry->defaults[(size_t) (element * entry->stride + lane)];
}

juce::String DomainStateRegistry::getId(Handle handle) const
{
    auto* entry = entryFor(handle);
    return entry != nullptr ? entry->id : juce::String();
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

bool DomainStateRegistry::countsAsEdit(Handle handle) const noexcept
{
    auto* entry = entryFor(handle);
    return entry == nullptr || entry->countsAsEdit;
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

    entry->activeCount.store(entry->defaultActiveCount, std::memory_order_relaxed);

    // One bump for the whole entry, not one per element: a watcher compares a single counter, so a
    // per-element bump would cost 512 atomic RMWs to deliver exactly the one callback this does.
    entry->version.fetch_add(1, std::memory_order_release);
}

void DomainStateRegistry::resetAllToDefault()
{
    for (int index = 0; index < (int) entries.size(); ++index)
        resetToDefault(Handle(index));
}

void DomainStateRegistry::resetScopeToDefault(const ParameterScope scope)
{
    // The same walk resetAllToDefault() makes, filtered. A per-scope index would save nothing here:
    // this runs once per Init press over eighteen entries, on the message thread.
    for (int index = 0; index < (int) entries.size(); ++index)
        if (entries[(size_t) index]->scope == scope)
            resetToDefault(Handle(index));
}

std::vector<DomainStateRegistry::Handle> DomainStateRegistry::getHandles(const ParameterScope scope) const
{
    std::vector<Handle> handles;

    for (int index = 0; index < (int) entries.size(); ++index)
        if (entries[(size_t) index]->scope == scope)
            handles.push_back(Handle(index));

    return handles;
}

std::vector<DomainStateRegistry::Handle> DomainStateRegistry::getAllHandles() const
{
    std::vector<Handle> handles;
    handles.reserve(entries.size());

    for (int index = 0; index < (int) entries.size(); ++index)
        handles.push_back(Handle(index));

    return handles;
}

void DomainStateRegistry::appendValues(const Handle handle, std::vector<float>& out) const
{
    if (const auto* entry = entryFor(handle))
    {
        for (const auto& value : entry->values)
            out.push_back(value.load(std::memory_order_relaxed));

        out.push_back((float) entry->activeCount.load(std::memory_order_relaxed));
    }
}

void DomainStateRegistry::appendDefaultValues(const Handle handle, std::vector<float>& out) const
{
    if (const auto* entry = entryFor(handle))
    {
        out.insert(out.end(), entry->defaults.begin(), entry->defaults.end());
        out.push_back((float) entry->defaultActiveCount);
    }
}

//==============================================================================

namespace
{
    /**
        The entry node carrying `id`, or an invalid tree if the domain-state node holds none.

        A linear scan rather than an index, because the tree's order is whatever the writing build
        used and is not required to match the layout's. Runs once per entry per load, on the message
        thread, over a handful of children.
    */
    juce::ValueTree findEntryNode(const juce::ValueTree& domainStateNode, const juce::String& id)
    {
        for (const auto child : domainStateNode)
            if (child.hasType(DomainStateConfigs::entryNodeID)
                && child.getProperty(DomainStateConfigs::entryIdProperty).toString() == id)
                return child;

        return {};
    }

    /**
        Reads a packed float blob out of a property, whichever of its two shapes it arrived in.

        @param property    the entry node's data property.
        @param destination filled only when this returns true; untouched otherwise.
        @returns whether the property held a blob at all -- not whether the blob is the right length,
                 which only the entry's own shape can decide.
    */
    bool readBlob(const juce::var& property, juce::MemoryBlock& destination)
    {
        if (auto* binary = property.getBinaryData())
        {
            destination = *binary;
            return true;
        }

        // The second shape: a hand-authored plain-text fixture can carry the blob as bare base64
        // under the unprefixed attribute name, which comes back as a string rather than as binary.
        // JUCE's own XML round trip does not need this -- it writes binary under a "base64:" prefix
        // and decodes it on the way back -- but accepting it is what keeps a fixture writable by
        // hand, which is the entire reason the plain-text path exists.
        if (property.isString())
            return destination.fromBase64Encoding(property.toString());

        return false;
    }
}

//==============================================================================

void DomainStateRegistry::writeInto(juce::ValueTree& parentState) const
{
    writeEntriesInto(parentState, getAllHandles());
}

void DomainStateRegistry::writeEntriesInto(juce::ValueTree& parentState, const std::vector<Handle>& handles) const
{
    if (! parentState.isValid())
        return;

    // Remove before appending rather than updating in place: a tree that came from a load already
    // carries a domain-state node, and appending a second one would leave a load reading whichever
    // getChildWithName() reached first.
    parentState.removeChild(parentState.getChildWithName(DomainStateConfigs::domainStateTreeID), nullptr);

    juce::ValueTree node(DomainStateConfigs::domainStateTreeID);
    node.setProperty(DomainStateConfigs::versionProperty, DomainStateConfigs::layoutVersion, nullptr);

    for (const auto handle : handles)
    {
        const auto* entry = entryFor(handle);

        if (entry == nullptr)
            continue;

        juce::ValueTree entryNode(DomainStateConfigs::entryNodeID);
        entryNode.setProperty(DomainStateConfigs::entryIdProperty, entry->id, nullptr);

        const auto floatCount = entry->values.size();

        if (floatCount == 1)
        {
            entryNode.setProperty(DomainStateConfigs::entryValueProperty,
                                  entry->values[0].load(std::memory_order_relaxed), nullptr);
        }
        else
        {
            entryNode.setProperty(DomainStateConfigs::entryCountProperty, entry->elementCount, nullptr);
            entryNode.setProperty(DomainStateConfigs::entryActiveProperty,
                                  entry->activeCount.load(std::memory_order_relaxed), nullptr);

            juce::MemoryBlock blob;

            {
                // Scoped so the stream flushes and sizes the block before the var copies it.
                juce::MemoryOutputStream stream(blob, false);

                for (size_t i = 0; i < floatCount; ++i)
                    stream.writeFloat(entry->values[i].load(std::memory_order_relaxed));
            }

            entryNode.setProperty(DomainStateConfigs::entryDataProperty, juce::var(blob), nullptr);
        }

        node.appendChild(entryNode, nullptr);
    }

    parentState.appendChild(node, nullptr);
}

bool DomainStateRegistry::hasEntryIn(const juce::ValueTree& parentState, const Handle handle) const
{
    return findEntryNode(parentState.getChildWithName(DomainStateConfigs::domainStateTreeID), getId(handle)).isValid();
}

DomainStateRegistry::LoadResult DomainStateRegistry::readFrom(const juce::ValueTree& parentState)
{
    return readEntriesFrom(parentState, getAllHandles());
}

DomainStateRegistry::LoadResult DomainStateRegistry::readEntriesFrom(const juce::ValueTree& parentState,
                                                                     const std::vector<Handle>& handles)
{
    LoadResult result;

    const auto node = parentState.getChildWithName(DomainStateConfigs::domainStateTreeID);

    if (! node.isValid())
    {
        for (const auto handle : handles)
            resetToDefault(handle);

        result.entriesDefaulted = (int) handles.size();
        return result;
    }

    for (const auto handle : handles)
        readEntry(handle, node, result);

    return result;
}

void DomainStateRegistry::readEntry(Handle handle, const juce::ValueTree& domainStateNode, LoadResult& result)
{
    auto* entry = entryFor(handle);

    if (entry == nullptr)
        return;

    const auto entryNode = findEntryNode(domainStateNode, entry->id);

    // Rule 1: declared but absent from the tree. The common case for a preset written by an older
    // build, so it is a default rather than a complaint.
    if (! entryNode.isValid())
    {
        resetToDefault(handle);
        ++result.entriesDefaulted;
        return;
    }

    if (entry->values.size() == 1)
    {
        const auto value = entryNode.getProperty(DomainStateConfigs::entryValueProperty);

        // A node that exists but carries nothing readable is malformed rather than absent: something
        // wrote it, so the two are worth telling apart.
        if (value.isVoid())
        {
            resetToDefault(handle);
            ++result.entriesMalformed;
            return;
        }

        set(handle, 0, (float) (double) value);
        ++result.entriesRestored;
        return;
    }

    const auto countProperty = entryNode.getProperty(DomainStateConfigs::entryCountProperty);
    juce::MemoryBlock blob;

    if (countProperty.isVoid() || ! readBlob(entryNode.getProperty(DomainStateConfigs::entryDataProperty), blob))
    {
        resetToDefault(handle);
        ++result.entriesMalformed;
        return;
    }

    const int savedCount = countProperty;

    // Rule 4: the blob's length has to be exactly what the saved element count and the CURRENT stride
    // predict. That product is also what catches a stride change, which is why the stride itself is
    // not written -- a separately stored stride could disagree with the blob it describes.
    if (savedCount < 0 || blob.getSize() != (size_t) savedCount * (size_t) entry->stride * sizeof(float))
    {
        resetToDefault(handle);
        ++result.entriesMalformed;
        return;
    }

    // Reset before copying, so elements the saved data does not reach land on their declared default
    // rather than on whatever this entry happened to be holding.
    resetToDefault(handle);

    const int copyCount = juce::jmin(savedCount, entry->elementCount);

    juce::MemoryInputStream stream(blob, false);

    for (int element = 0; element < copyCount; ++element)
        for (int lane = 0; lane < entry->stride; ++lane)
            set(handle, element, stream.readFloat(), lane);

    const auto activeProperty = entryNode.getProperty(DomainStateConfigs::entryActiveProperty);

    if (! activeProperty.isVoid())
        setActiveCount(handle, activeProperty);

    // Rule 3: a count that disagrees with the layout is a partial restore, not a clean one -- the
    // values that arrived are kept, and the caller is told the entry did not come back whole.
    if (savedCount == entry->elementCount)
        ++result.entriesRestored;
    else
        ++result.entriesDefaulted;
}
