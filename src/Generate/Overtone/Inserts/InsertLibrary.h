/*
  ==============================================================================

    InsertLibrary.h
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Core/Parameters/ParameterFormats.h"
#include "Core/Parameters/ParameterRegistry.h"
#include "Generate/Overtone/Inserts/HarmonicInsert.h"

#include <memory>
#include <utility>
#include <vector>

class HarmonicChainState;
class ModulationUiState;

//==============================================================================
/** One generic parameter as an editor shows it. */
struct InsertParamSpec
{
    juce::String name;
    float defaultValue = 0.0f;
    ParameterFormats::Unit unit = ParameterFormats::Unit::Normalised;
    float displayMin = 0.0f, displayMax = 1.0f;
    bool logarithmic = false;
    int decimals = 2;
};

//==============================================================================
/**
    Everything the UI needs to know about one effect type, without holding an instance of it.

    Every field is a property of the TYPE rather than of a placed instance, which is what makes this
    reachable from the message thread at all: the engine owns every insert instance privately and
    runs them on the audio thread, so a face that had to ask an instance what it supports could not
    be written.
*/
struct InsertDescription
{
    /**
        Paints this effect's compact preview into `area`.

        The band an occupied slot shows between its header and its depth row. Non-interactive: it is
        a picture of what the effect is doing, and clicking it opens the expanded editor rather than
        editing anything in place.

        A raw function pointer rather than std::function, deliberately: everything else in this
        struct is a type-level fact, and std::function would admit a capturing lambda -- which would
        imply per-instance state that this struct's whole design says does not exist.

        Null for an effect with nothing to draw yet, in which case the slot leaves the band empty.
        That is not a second layout: the band is still there and still the click target.

        Message thread only. Reads `state` for the given block; must not write it.

        @param g     the graphics context, already clipped to the slot.
        @param area  the band to paint into, in the slot's own coordinates.
        @param state the domain-state registry holding this effect's own entries.
        @param params the block's parameter values and options.
        @param block the 0-based insert block this face is showing.
        @param generator the 0-based generator this face belongs to.
    */
    using PreviewPainter = void (*)(juce::Graphics& g, juce::Rectangle<int> area,
                                    const DomainStateRegistry& state, const InsertParams& params,
                                    int block, int generator);

    /**
        The domain-state entry IDs the preview depends on, for block `block`.

        A function of the block rather than a plain list, because describe() is static and
        type-level while the entries an effect reads are per-block. The slot registers one watch per
        returned ID and repaints when any of them changes.

        Null for an effect with no painter, or one whose picture depends on nothing that can change.

        @param block the 0-based insert block whose entries are wanted.
        @param generator the 0-based generator owning them.
    */
    using PreviewWatchIds = juce::StringArray (*)(int block, int generator);

    /** What the effect is called, on the picker and on an occupied slot's header. */
    juce::String name;

    /** Which of the three targets the effect can reach. The rest are greyed on the face. */
    InsertTargets targets {};

    /**
        Whether the effect has controls that need more room than the compact face gives.

        What decides whether a click in a slot's preview band opens anything. An effect with nothing
        to open ignores the click rather than opening an empty window.
    */
    bool hasExpandedEditor = false;

    /** Whichever of the block's five generic parameters the effect uses, in row order. */
    std::vector<InsertParamSpec> parameters;

    /** The stored values and labels option `lane` offers given lane 0's value; null when the effect has no menus. */
    std::vector<std::pair<int, juce::String>> (*optionChoices)(int lane, int firstOption) = nullptr;

    /** The option `lane` actually runs for a `stored` value given lane 0's, or null when every stored value is offered. */
    int (*effectiveOption)(int lane, int firstOption, int stored) = nullptr;

    /** The manual entry the shared editor's controls open, or empty for the slot's own. */
    juce::String manualAnchor;

    /** Whether the editor adds a knob for the phase depth, named Amount. */
    bool showsPhaseDepth = false;

    /** How this effect draws itself on the compact face, or null for an empty band. */
    PreviewPainter paintPreview = nullptr;

    /** What the slot watches to know the preview is stale, or null for a static picture. */
    PreviewWatchIds previewWatchIds = nullptr;

    /** Whether the effect honours the Phase Cycles toggle, which decides whether the slot menu offers it. */
    bool hasPhaseCycles = false;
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
        Builds `type`'s expanded editor for one insert block, or nullptr when it has none.

        Here rather than on HarmonicInsert for the same reason every other piece of metadata is: the
        engine owns each insert instance privately and runs it on the audio thread, so nothing on
        screen can hold one to ask. An editor is a property of the TYPE.

        Returns nullptr exactly when `describe(type).hasExpandedEditor` is false -- the flag is what
        decides whether a slot's preview band opens anything, so the two must agree.

        **It takes the block for the same reason the engine's factory does**, and the two are not
        the same object: an effect's bulk state lives in a per-block domain-state entry, and an
        editor edits the entry belonging to the block it was opened from. Handing it the type alone
        would leave five slots editing one curve.

        Allocates. Message thread only.

        @param type        an occupant value as stored in domain state.
        @param domainState the registry an editor reads and writes its own per-block entry in. Must
                           outlive the editor.
        @param watcher     what an editor polls so a preset load redraws it. Must outlive the editor.
        @param registry    holds the block's parameters. Must outlive the editor.
        @param modulation  what the editor's controls wire to, or null. Must outlive the editor.
        @param chain       the block's options. Must outlive the editor.
        @param block       the 0-based insert block whose state the editor edits.
        @param generator   the 0-based generator owning that block.
    */
    [[nodiscard]] virtual std::unique_ptr<juce::Component> createEditor(int type,
                                                                        DomainStateRegistry& domainState,
                                                                        DomainStateWatcher& watcher,
                                                                        ParameterRegistry& registry,
                                                                        ModulationUiState* modulation,
                                                                        HarmonicChainState& chain,
                                                                        int block, int generator) const = 0;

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
