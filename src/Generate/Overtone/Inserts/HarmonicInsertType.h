/*
  ==============================================================================

    HarmonicInsertType.h
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/DomainStateRegistry.h"
#include "Generate/Overtone/Inserts/HarmonicInsert.h"
#include "Generate/Overtone/Inserts/InsertLibrary.h"
#include "Generate/Overtone/Inserts/DisperserInsert.h"
#include "Generate/Overtone/Inserts/FilterInsert.h"
#include "Generate/Overtone/Inserts/RemapInsert.h"

#include <memory>

//==============================================================================
/**
    The library of harmonic effects: what exists, what each is called, and how one is constructed.

    One file so that adding an effect is one enumerator, one display name and one factory case --
    rather than a search for every switch that has to learn about it. The picker, the slot face and
    the engine all read this; none of them names a concrete effect type.

    It holds the effects the demo needs, and any other occupant value resolves to nothing and leaves
    its slot empty.
*/
class HarmonicInsertTypeInfo
{
public:
    /** Nothing to construct: this type is a named scope for shared declarations, not an object. */
    HarmonicInsertTypeInfo() = delete;

    /**
        Which effect occupies a block. Stored in domain state as this enum's integer value.

        `None` is 0 and is not an effect -- it is what an empty block holds, so one value carries
        both "is anything here" and "what is here". Every effect added later takes the next integer
        and **keeps it forever**: the value is written into every saved preset, so reordering these
        enumerators silently reinterprets what a user placed.
    */
    enum class Type
    {
        None = 0,
        Remap = 1,
        Filter = 2,
        Disperser = 3
    };

    /**
        How many real effects the library holds, `None` excluded.

        Derived nowhere -- an enum cannot be counted portably -- so it is authored beside the enum and
        moves with it. It is also the width of the engine's per-block instance array, so an effect
        added to the enum without a bump here would be constructed for no block and never selected.
    */
    static constexpr int libraryCount = 3;

    // The occupant entry's declared range has to be able to hold every type this library defines,
    // because the domain-state registry clamps to that range on load: a type above the ceiling would
    // be silently rewritten, presenting as an effect the user placed and cannot get back. The
    // ceiling is authored wide rather than derived from here, because deriving it would mean the
    // parameter tier including this header and inverting the layering.
    static_assert((float) libraryCount <= DomainStateConfigs::chainOccupantMax,
                  "the insert library has outgrown the occupant entry's declared range");

    /**
        Whether `occupant` names a real effect in this build.

        The guard every reader of the occupant entry needs, and not a defensive nicety: a preset
        written by a later build can name a type this one does not have, and the honest answer there
        is an empty slot rather than an out-of-range lookup.

        @param occupant an occupant value as stored in domain state.
    */
    [[nodiscard]] static bool isInLibrary(const int occupant) noexcept
    {
        return occupant > 0 && occupant <= libraryCount;
    }

    /**
        What `type` is called on the picker and on an occupied slot's header.

        Empty for `None`, which is never displayed: an empty slot draws its dummy rather than a name.

        @param type the effect type to name.
    */
    [[nodiscard]] static juce::String displayName(const Type type)
    {
        switch (type)
        {
            case Type::None:  return {};
            case Type::Remap: return RemapInsert::displayName();
            case Type::Filter: return FilterInsert::displayName();
            case Type::Disperser: return DisperserInsert::displayName();
        }

        return {};
    }

    /**
        What `type` is: its name, its targets, whether it has an expanded editor, and what its
        generic parameters are called.

        Empty for `None` and for any type this build does not have. All four are type-level facts
        rather than instance state, which is what lets the UI ask without holding an insert.

        @param type the effect type to describe.
    */
    [[nodiscard]] static InsertDescription describe(const Type type)
    {
        switch (type)
        {
            case Type::None:  return {};
            case Type::Remap: return RemapInsert::describe();
            case Type::Filter: return FilterInsert::describe();
            case Type::Disperser: return DisperserInsert::describe();
        }

        return {};
    }

    /**
        Constructs one instance of `type` for one insert block, or nullptr for `None`.

        Allocates, so message thread only. The engine builds every instance it will ever need up
        front and never calls this from the audio thread -- which is what keeps an effect's lifetime
        out of the cook entirely.

        **It takes the block, and that is not a convenience.** An effect whose state is too large for
        the automatable tier -- a curve, a table -- keeps it in a per-block domain-state entry, and an
        instance has to resolve its own entry at construction because resolve() hashes a string and
        can never run on the audio thread. An effect with no such state simply ignores both arguments.

        @param type        the effect type to construct.
        @param domainState the registry an effect resolves its own per-block entries out of. Must
                           outlive every instance built here.
        @param block       the 0-based insert block this instance will occupy.
    */
    [[nodiscard]] static std::unique_ptr<HarmonicInsert> create(const Type type,
                                                                const DomainStateRegistry& domainState,
                                                                const int block,
                                                                const int generator = 0)
    {
        switch (type)
        {
            case Type::None:  return nullptr;
            case Type::Remap: return std::make_unique<RemapInsert>(domainState, block, generator);
            case Type::Filter: return std::make_unique<FilterInsert>();
            case Type::Disperser: return std::make_unique<DisperserInsert>();
        }

        return nullptr;
    }

    /**
        The library the plugin actually ships, as the interface a slot holds.

        A function-local static rather than a namespace-scope object, so it cannot be read before it
        is constructed. The object is stateless and shared by every slot.
    */
    [[nodiscard]] static const InsertLibrary& shipping();
};

//==============================================================================
/**
    HarmonicInsertTypeInfo presented as an InsertLibrary, which is what a slot holds.

    Stateless, so one shared instance serves every slot. It exists as a separate class rather than
    as virtual methods on the info class because the info class is a named scope with no objects --
    it is deleted, not instantiable.

    **createEditor() is defined out of line, and that is load-bearing rather than tidiness.** It
    constructs a real UI component, so an inline definition would put the whole graphics stack --
    BaseComponent, ConfigFactory, every config it reaches -- into this header. OvertoneEngine
    includes this header, so the audio engine would then depend on the widget library.
*/
class ShippingInsertLibrary  : public InsertLibrary
{
public:
    /** Every type the shipping library holds, in enum order. Empty until the remap insert. */
    [[nodiscard]] std::vector<int> availableTypes() const override
    {
        std::vector<int> types;

        for (int type = 1; type <= HarmonicInsertTypeInfo::libraryCount; ++type)
            types.push_back(type);

        return types;
    }

    /**
        Builds an effect's expanded editor, or nullptr for a type that has none.

        @param type        an occupant value; anything outside the library has no editor.
        @param domainState the registry the editor reads and writes its own entry in.
        @param watcher     what the editor polls so a preset load redraws it.
        @param registry    holds the block's parameters.
        @param modulation  what the editor's controls wire to, or null.
        @param chain       the block's options.
        @param block       the 0-based insert block whose state the editor edits.
        @param generator   the 0-based generator owning that block.
    */
    [[nodiscard]] std::unique_ptr<juce::Component> createEditor(int type,
                                                                DomainStateRegistry& domainState,
                                                                DomainStateWatcher& watcher,
                                                                ParameterRegistry& registry,
                                                                ModulationUiState* modulation,
                                                                HarmonicChainState& chain,
                                                                int block, int generator) const override;

    /** @param type an occupant value; anything outside the library describes as nothing. */
    [[nodiscard]] InsertDescription describe(const int type) const override
    {
        if (! HarmonicInsertTypeInfo::isInLibrary(type))
            return {};

        return HarmonicInsertTypeInfo::describe((HarmonicInsertTypeInfo::Type) type);
    }
};
