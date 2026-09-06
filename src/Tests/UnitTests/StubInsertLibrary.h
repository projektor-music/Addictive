/*
  ==============================================================================

    StubInsertLibrary.h
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Generate/Overtone/Inserts/InsertLibrary.h"

#include <functional>
#include <map>
#include <vector>

//==============================================================================
/**
    A test-only insert library, so the slot face can be exercised before any effect ships.

    **It is never registered anywhere and never ships.** The shipping library is empty until the
    remap insert arrives, so without this the compact face -- the toggles, the greying, the remove
    button, the picker's own rendering -- could not be shown occupied at all and would go unverified
    until long after it was written. That is the exact reason `InsertLibrary` is an interface.

    Types are added by the test that needs them, so a case can state the shape it is testing (an
    effect that reaches one target, an effect with an expanded editor, an effect with a very long
    name) rather than working around whatever the shipping library happens to hold.
*/
class StubInsertLibrary  : public InsertLibrary
{
public:
    /**
        Adds a type, or replaces one already added under the same occupant value.

        @param type        The occupant value, as stored in domain state. Never 0.
        @param description What that type is.
    */
    void add(const int type, InsertDescription description)
    {
        if (std::find(order.begin(), order.end(), type) == order.end())
            order.push_back(type);

        descriptions[type] = std::move(description);
    }

    /**
        Adds a type that reaches all three targets and has no expanded editor, which is the shape
        most cases want.

        @param type The occupant value, as stored in domain state. Never 0.
        @param name What the type is called.
    */
    void addSimple(const int type, const juce::String& name)
    {
        InsertDescription description;

        description.name = name;
        description.targets = { true, true, true };

        add(type, description);
    }

    /**
        Makes every type with an expanded editor build a plain component, or `maker` if one is set.

        A case that wants to identify the editor it opened -- to watch it be destroyed, say -- sets
        its own maker; every other case gets something that is simply not null.
    */
    std::function<std::unique_ptr<juce::Component>()> maker;

    /** @see InsertLibrary::availableTypes */
    [[nodiscard]] std::vector<int> availableTypes() const override { return order; }

    /**
        @param type        an occupant value; only a type declaring an expanded editor gets one.
        @param domainState ignored: a stub editor has no state of its own to edit.
        @param watcher     ignored, for the same reason.
        @param block       ignored, for the same reason.
    */
    [[nodiscard]] std::unique_ptr<juce::Component> createEditor(const int type,
                                                                DomainStateRegistry& domainState,
                                                                DomainStateWatcher& watcher,
                                                                const int block) const override
    {
        juce::ignoreUnused(domainState, watcher, block);

        if (! describe(type).hasExpandedEditor)
            return nullptr;

        return maker ? maker() : std::make_unique<juce::Component>();
    }

    /** @param type an occupant value; anything this stub was not given describes as nothing. */
    [[nodiscard]] InsertDescription describe(const int type) const override
    {
        const auto found = descriptions.find(type);

        return found == descriptions.end() ? InsertDescription {} : found->second;
    }

private:
    // Insertion order rather than the map's, so a case can assert what the picker LISTS as well as
    // what it holds.
    std::vector<int> order;
    std::map<int, InsertDescription> descriptions;
};
