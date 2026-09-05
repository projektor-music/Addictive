/*
  ==============================================================================

    InsertLibrary.h
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Generate/Overtone/Inserts/HarmonicInsert.h"

#include <memory>
#include <vector>

//==============================================================================
/**
    Everything the UI needs to know about one effect type, without holding an instance of it.

    All four fields are properties of the TYPE rather than of a placed instance, which is what makes
    this reachable from the message thread at all: the engine owns every insert instance privately
    and runs them on the audio thread, so a face that had to ask an instance what it supports could
    not be written.
*/
struct InsertDescription
{
    /** What the effect is called, on the picker and on an occupied slot's header. */
    juce::String name;

    /** Which of the three targets the effect can reach. The rest are greyed on the face. */
    InsertTargets targets {};

    /**
        Whether the effect has controls that need more room than the compact face gives.

        What decides whether a slot's header carries a pop-out button at all. An effect with nothing
        to open gets no button rather than a dead one.
    */
    bool hasExpandedEditor = false;

    /** Display names for whichever of the block's five generic parameters the effect uses. */
    juce::StringArray parameterNames;
};

//==============================================================================
/**
    The set of effect types a slot can offer and describe.

    An interface rather than a call straight into the shipping library, and the reason is worth
    stating because it looks like indirection for its own sake: the shipping library is EMPTY until
    the remap insert arrives, so a slot written against it directly could never be shown occupied,
    and the whole compact face -- the toggles, the greying, the remove button, the picker's own
    rendering -- would go unverified until long after it was written.

    It is also better layering on its own terms. A slot depends on "a library", not on "the library",
    and knows nothing about how effect types are enumerated.

    Message thread only: every method allocates.
*/
class InsertLibrary
{
public:
    /** Virtual, because a slot holds a library through this base. */
    virtual ~InsertLibrary() = default;

    /**
        The occupant values a picker may offer, in the order they should be listed.

        Never contains zero, which is not an effect but the absence of one.
    */
    [[nodiscard]] virtual std::vector<int> availableTypes() const = 0;

    /**
        Builds `type`'s expanded editor, or nullptr when it has none.

        Here rather than on HarmonicInsert for the same reason every other piece of metadata is: the
        engine owns each insert instance privately and runs it on the audio thread, so nothing on
        screen can hold one to ask. An editor is a property of the TYPE.

        Returns nullptr exactly when `describe(type).hasExpandedEditor` is false -- the flag is what
        decides whether a slot even shows a pop-out button, so the two must agree.

        Allocates. Message thread only.

        @param type an occupant value as stored in domain state.
    */
    [[nodiscard]] virtual std::unique_ptr<juce::Component> createEditor(int type) const = 0;

    /**
        What `type` is, or a default-constructed description when this library has no such type.

        A preset written by a later build can name a type that does not exist here, and an empty
        description -- no name, no targets, no editor -- is the honest answer to that.

        @param type an occupant value as stored in domain state.
    */
    [[nodiscard]] virtual InsertDescription describe(int type) const = 0;

protected:
    /** Protected, because this class is only ever constructed as the base of a real library. */
    InsertLibrary() = default;
};
