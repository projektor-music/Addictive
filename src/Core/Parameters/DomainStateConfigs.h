/*
  ==============================================================================

    DomainStateConfigs.h
    Created: 26 Aug 2026 7:46:41pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/MusicalScale/MusicalScale.h"
#include "Core/Parameters/EffectConfigs.h"
#include "Core/Parameters/MixConfigs.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Parameters/ParameterScope.h"
#include "Core/Util/Constants.h"

#include <algorithm>
#include <functional>
#include <vector>

//==============================================================================
/**
    Every domain-state entry's ID, kind, shape, range and default, in one place, plus the node and
    property names its serialized form is written under.

    Domain state is the plugin's second value tier: state a preset must carry and a modulator must be
    able to reach, but that is deliberately NOT an automatable host parameter. The host's parameter
    budget is the reason -- a boolean needs threshold semantics once modulated rather than a
    continuous range, and bulk array data would consume that budget by an order of magnitude more
    than it is worth.

    Header-only and inline: there is no owner and no initialization order to reason about, the same
    arrangement the automatable tier's own declaration file uses.

    Shapes are stated as separate elementCount/stride/min/max values rather than as range or array
    objects, so the registry (allocating the storage) and the UI (displaying or clamping a value) can
    both read the same numbers without either owning the other's representation.

    Kind and DefaultGenerator live here rather than on the registry because the declarations below
    need them to state themselves, and the include direction is one-way: the registry includes this
    file, never the reverse. The registry aliases both back into its own scope, so a caller still
    spells them DomainStateRegistry::Kind and DomainStateRegistry::DefaultGenerator.

    The original IDs are flat and carry no section prefix, so generators above the first are named
    through generatorEntryID() -- the same precedent as the automatable tier.
*/
class DomainStateConfigs
{
public:
    /** Nothing to construct: this type is a named scope for shared declarations, not an object. */
    DomainStateConfigs() = delete;

    /**
        What a value MEANS, not how it is stored -- every entry stores float regardless.

        Uniform float storage is what lets one registry hold every entry without the storage type
        varying per entry, and what will let a modulator write to any of them through one path. The
        kind is carried alongside so the UI and serialization can still interpret a value correctly.

        Bool is stored as 0.0f/1.0f and read back with a > 0.5f test. Int and Enum are stored as
        exact whole numbers and are the caller's responsibility to keep whole -- nothing rounds on
        write.
    */
    enum class Kind
    {
        Bool,   // 0.0f or 1.0f; read back with > 0.5f
        Int,    // a whole number the caller must keep whole
        Float,  // any value inside the declared range
        Enum    // a whole number indexing a set the caller knows
    };

    /**
        How a value's default is produced, given its element index and its lane.

        A function rather than a stored constant because the defaults that matter here are formulas of
        the index -- a saw's harmonic volumes are standardSeriesGain / (element + 1), which as 512 authored numbers
        would be unreadable and unmaintainable. `lane` is always 0 for a stride-1 entry.

        Evaluated once per (element, lane) at registry construction and never again, so it may be as
        expensive as it needs to be. It must be pure: the same inputs must always give the same
        result, or a reset would not restore what construction produced.
    */
    using DefaultGenerator = std::function<float(int element, int lane)>;

    /**
        One entry, fully declared -- everything the registry needs to allocate and initialise it.

        The complete set of these is fixed at construction and nothing is added afterwards, which is
        what lets the registry hand out handles that can never be invalidated.

        elementCount is how many logical elements the entry holds; a scalar is 1. stride is how many
        floats make one logical element -- 1 for an ordinary array, 3 for a breakpoint curve whose
        points each carry a position, a value and a tension. The registry allocates
        elementCount * stride floats and addresses them as (element, lane).

        rangeMin/rangeMax are in plain units, not normalised, and every write is clamped to them. A
        Bool declares 0..1 like any other entry; nothing special-cases it.

        defaultActiveCount is how many elements a fresh or reset entry counts as meaningful. It is
        the shape a VARIABLE-LENGTH entry needs and a fixed-length one has no use for, so a negative
        value -- the default -- means "all of them" and keeps every existing declaration unchanged.
        Without it a curve declared with room for sixteen points would come back from a reset with
        sixteen live points rather than the two it starts life with, since a reset has nothing else
        to restore the count from.
    */
    struct EntryDeclaration
    {
        /**
            Which component this entry belongs to. FIRST on purpose.

            Aggregate initialisation allows trailing members to be omitted, so a scope at the end of
            this struct would silently default on any declaration that forgot it -- and a forgotten
            scope is invisible: the entry simply stops being reset by its own component's Init.
            First, omitting it is a type error at the declaration's own line.
        */
        ParameterScope scope;

        juce::String id;
        Kind kind = Kind::Float;
        int elementCount = 1;
        int stride = 1;
        float rangeMin = 0.0f;
        float rangeMax = 1.0f;
        DefaultGenerator defaultGenerator;
        int defaultActiveCount = -1;

        /** Whether changing this entry marks its preset modified; false for view state a preset saves but nobody edits as sound. */
        bool countsAsEdit = true;
    };

    /**
        Type name of the domain-state node attached to the parameter state tree.

        Part of the saved state, not just an in-memory label: a preset written under one name will not
        load under another, so this is not free to rename once presets exist in the wild.
    */
    static inline juce::String domainStateTreeID = "DOMAINSTATE";

    /** Type name of one entry's node inside the domain-state node. Part of the saved state. */
    static inline juce::String entryNodeID = "ENTRY";

    /** Property holding an entry's ID, which is what a load matches against the declared layout. */
    static inline juce::String entryIdProperty = "id";

    /**
        Property holding the whole value of a single-float entry, written as readable text.

        Written only when elementCount * stride == 1. A scalar in a preset is worth being able to read
        and hand-edit; a 512-element array is not, and gets the packed blob below instead.
    */
    static inline juce::String entryValueProperty = "value";

    /**
        Property holding a multi-element entry's values as one packed little-endian float blob.

        Written only when elementCount * stride > 1. A juce::var holding a MemoryBlock stringifies
        through base64 on its way into XML, so this round-trips through the existing preset path with
        no encoder of our own.
    */
    static inline juce::String entryDataProperty = "data";

    /** How many elements the blob was written with, so a load can detect a changed shape. */
    static inline juce::String entryCountProperty = "count";

    /** How many of those elements were meaningful at save time. */
    static inline juce::String entryActiveProperty = "active";

    /**
        Property holding the layout version stamped on every save.

        Written always, read by nothing yet: whether a preset is rejected, migrated or loaded blind is
        a whole-preset decision that has not been made, and gating this one node would leave a preset
        half-checked. Bump layoutVersion when an existing entry's MEANING changes -- a range
        reinterpreted, a unit changed, an enum's values reordered -- not when an entry is added, since
        an absent entry already loads at its default.
    */
    static inline juce::String versionProperty = "version";

    /** The current layout version. See versionProperty for when this is bumped. */
    static constexpr int layoutVersion = 3;

    /** `id` for generator `generator`, 0-based. @see ParameterConfigs::generatorID */
    [[nodiscard]] static juce::String generatorEntryID(const int generator, const juce::String& id)
    {
        return ParameterConfigs::generatorID(generator, id);
    }

    /** Which generators the patch holds, one Bool per slot; only slot 0 starts held. */
    static inline juce::String generatorRosterID = "generator_roster";

    /** Whether the anchor amp envelope shapes this generator's output; true by default. */
    static inline juce::String oscAmpEnvID = "osc_amp_env";

    /**
        The oscillator's output mute.

        Boolean, false by default, so a new patch is audible rather than silent.
    */
    static inline juce::String oscMuteID = "osc_mute";

    /**
        The oscillator's output polarity invert.

        Boolean, false by default. Domain state rather than an automatable parameter because it is a
        boolean: the moment a modulator reaches it, a continuous automation range would have to invent
        threshold semantics for a value that only ever has two states.
    */
    static inline juce::String oscPolarityID = "osc_polarity";

    /** Whether the oscillator's output is hard-clipped at full scale. Exclusive with the soft clip. */
    static inline juce::String oscHardClipID = "osc_hard_clip";

    /** Whether the oscillator's output is soft-clipped through a tanh curve. Exclusive with the hard one. */
    static inline juce::String oscSoftClipID = "osc_soft_clip";

    /**
        The key the oscillator's scale correction is built on.

        An enum in 0..11 -- semitones above C, C being 0 -- defaulting to C. Domain state rather than
        an automatable parameter because it is a discrete structural choice a preset must carry, not a
        continuous quantity a host should be sweeping; the same reasoning that puts the two booleans
        above here.

        Stays meaningful while the scale is Off, and is deliberately not disabled there: the component
        has no dead controls, so a user can set the key first and pick a collection afterwards.
    */
    static inline juce::String oscScaleKeyID = "osc_scale_key";

    /**
        Which interval collection the oscillator's pitch is corrected into.

        An enum indexing MusicalScale::Scale, defaulting to Off -- so a new patch corrects nothing
        until the user picks a collection. The declared range below is derived from the enum's last
        member rather than authored, so a collection added later cannot fall outside it and be
        silently clamped on load.
    */
    static inline juce::String oscScaleTypeID = "osc_scale_type";

    /**
        Which rotation of the collection is active.

        A 0-based enum defaulting to 0. ONE range is declared across every collection, wide enough for
        the widest, rather than a range that varies with the scale -- an entry declares one shape and
        nothing re-declares it when a sibling changes. So a value legal for a seven-rotation collection
        can be left behind by a switch to a five-rotation one, and that stale value is interpreted
        where it is read (MusicalScale takes it modulo the rotation count) rather than corrected where
        it is written. Correcting on write would silently discard a rotation the user chose whenever
        they passed through a narrow collection on the way to another wide one.
    */
    static inline juce::String oscScaleModeID = "osc_scale_mode";

    /**
        Whether continuous coarse pitch is folded into the scale snap.

        Boolean, defaulting to TRUE -- the only entry in the layout that does not default to zero.
        With it on, sliding coarse pitch walks the scale in steps; with it off, coarse pitch glides
        freely over the snapped note. Stepped transposition always enters the snap and fine cent
        detune never does, because a cent control's whole purpose is being off-pitch and one that
        snapped would do nothing at all.
    */
    static inline juce::String oscScaleCoarseID = "osc_scale_coarse";

    /**
        Whether the played note's own pitch stays locked to the scale while frequencyOffset spreads
        the partials above it.

        Boolean, defaulting to TRUE. frequencyOffset is an additive Hz shift applied to every
        harmonic, the fundamental included -- so it drags the sounding pitch off its scale note as
        soon as it is non-zero. With this on, harmonic 1 alone is exempt from the offset: the note
        stays exactly where the scale put it, and every partial above it still spreads inharmonically
        around it. The sound stops being harmonic either way; what this decides is whether the PITCH
        goes with it.

        It does nothing at all while the collection is Off, because there is no key to lock to -- so
        a patch with no scale selected is unaffected by it in every respect.
    */
    static inline juce::String oscScaleFreqOffsetID = "osc_scale_freq_offset";

    /** The keyboard strip's own key, 0..11; dims keys only and never changes what a key plays. */
    static inline juce::String keyboardScaleKeyID = "keyboard_scale_key";

    /** The keyboard strip's MusicalScale::Scale; Off dims nothing. */
    static inline juce::String keyboardScaleTypeID = "keyboard_scale_type";

    /** The keyboard strip's rotation within its scale. */
    static inline juce::String keyboardScaleModeID = "keyboard_scale_mode";

    /** How many semitones a full upward pitch-wheel bend moves, 0..48. */
    static inline juce::String keyboardBendUpID = "keyboard_bend_up";

    /** How many semitones a full downward pitch-wheel bend moves, 0..48. */
    static inline juce::String keyboardBendDownID = "keyboard_bend_down";

    static constexpr int keyboardBendRangeMax = 48;
    static constexpr int keyboardBendRangeDefault = 12;

    /** How many voices may sound at once, 1..32; one voice is mono. */
    static inline juce::String voiceCountID = "voice_count";
    static constexpr int voiceCountDefault = 8;

    /** Whether a new note continues the running envelope and modulations instead of retriggering them. */
    static inline juce::String legatoID = "legato";

    /** 0 glides every note, 1 (the default) only a note overlapping a held one. */
    static inline juce::String glideOverlapID = "glide_overlap";

    /** Whether the glide time applies per octave. */
    static inline juce::String glideScaledID = "glide_scaled";

    /**
        Every harmonic's volume, as one entry of Constants::harmonicAmount elements.

        One id for the whole array, where the automatable tier needed 512 built by string
        concatenation -- which is the allocation the 2026-08-19 note-on bug was about, deleted rather
        than worked around.
    */
    static inline juce::String harmonicVolumeID = "harmonic_volume";

    /** The standard series' first harmonic; the default saw peaks at about full scale with it. */
    static constexpr float standardSeriesGain = 0.54f;

    /**
        Harmonic `element`'s default volume, as a 0..1 gain. Element is 0-based.

        The sawtooth the plugin must open on. standardSeriesGain / (partial) is a musical choice rather than an
        arbitrary rolloff: it is the "standard series" the harmonic editor's slope control blends
        toward and that its 0.5 snap position snaps to, so changing it changes what "standard" means
        in more than one place.

        The snap is not cosmetic and is not this tier's idea. These values lived as APVTS parameters
        until 2026-08-28, where a 0.0000001 step rounded every one of them onto a 1e-7 grid -- so
        that is what the engine has always read, what the three null-test fixtures were recorded
        with, and therefore what this has to keep producing for those baselines to stay valid.
        Reproduced through juce::NormalisableRange rather than by hand because it must match JUCE's
        own rounding rule exactly: the obvious std::round(v * 1e7f) / 1e7f form disagrees with it on
        81 of the 512 elements, by up to a full step. Domain state itself has no step and clamps
        only, so this function is the one place that grid still exists.

        Not the entry's generator itself but what the generator calls, so the harmonic editor can ask
        what a bar resets to without a second copy of the formula.

        @param element The harmonic's 0-based index.
    */
    static float harmonicVolumeDefault(const int element)
    {
        const juce::NormalisableRange<float> apvtsGrid(0.0f, 1.0f, 0.0000001f);

        return apvtsGrid.snapToLegalValue(standardSeriesGain / (float) (element + 1));
    }

    /**
        How many decimal places a harmonic volume prints to.

        Stated rather than derived from a step, which is the same call the automatable tier made for
        these values and for the same reason: the storage resolution is far finer than anything worth
        reading, so how many places a harmonic prints is a display decision with nothing to derive it
        from.
    */
    static constexpr int harmonicVolumeDecimals = 3;

    /**
        What harmonic `element`'s volume is called on screen. Element is 0-based.

        **Display names count partials from one where IDs count elements from zero**, which is the
        rule the automatable tier established and which does not die with those parameters -- the
        first harmonic is "Harmonic 1", stored at element 0. One function so the two never disagree,
        and so a test can assert the offset without building a UI.

        @param element The harmonic's 0-based index.
    */
    static juce::String harmonicVolumeDisplayName(const int element)
    {
        return "Harmonic " + juce::String(element + 1) + " Volume";
    }

    /**
        Every harmonic's phase, as one entry of Constants::harmonicAmount elements.

        The volume array's counterpart, and declared separately from it rather than as two lanes of
        one strided entry. Three reasons, and each would be enough on its own: the two have different
        defaults, they could be given different ranges, and a separate entry carries a separate
        version counter -- so editing a phase does not tell the volume bank to repaint.
    */
    static inline juce::String harmonicPhaseID = "harmonic_phase";

    /**
        Harmonic `element`'s default phase, as a 0..1 fraction of a cycle -- not radians.

        Alternating 0.5 on even elements and 0.0 on odd ones is what gives the default preset a
        deliberately low peak-to-RMS crest factor. It depends on the harmonics sitting at exact
        integer frequency ratios, so anything that breaks those ratios -- frequencyOffset in
        particular -- moves the peak while leaving RMS flat. That looks like a volume bug and has been
        reported as one; it is this phase relationship coming apart, working as designed.

        **Unsnapped, where harmonicVolumeDefault() is snapped, and the difference is not an
        inconsistency.** These values also lived as APVTS parameters carrying a 1e-7 step, but 0.5 and
        0.0 are exactly representable and sit exactly on that grid, so snapping them would change
        nothing -- verified against all 512 elements of all three null-test fixtures, not assumed.
        Reproducing a grid that has no effect would only make it look load-bearing.

        @param element The harmonic's 0-based index.
    */
    static float harmonicPhaseDefault(const int element)
    {
        return (element % 2 == 0) ? 0.5f : 0.0f;
    }

    /** How many decimal places a harmonic phase prints to. @see harmonicVolumeDecimals */
    static constexpr int harmonicPhaseDecimals = 3;

    /**
        What harmonic `element`'s phase is called on screen. Element is 0-based.

        Counts partials from one where the element index counts from zero, exactly as
        harmonicVolumeDisplayName() does and for the same reason.

        @param element The harmonic's 0-based index.
    */
    static juce::String harmonicPhaseDisplayName(const int element)
    {
        return "Harmonic " + juce::String(element + 1) + " Phase";
    }

    /**
        Every harmonic's frequency, as a RATIO of the fundamental rather than as a frequency.

        The third of the three per-harmonic arrays the plugin was specified with at its inception,
        and the last to exist. A ratio rather than a Hz value so a partial keeps its relationship to
        the note when the note moves -- storing frequencies would mean rewriting all 512 on every
        pitch change, and would make "the fifth partial" a thing that has to be recomputed rather
        than a thing that is stored.

        **Storage only for now, deliberately.** Nothing edits it: its real consumer is the remap
        insert, and designing a third bar row against no user is what that decision declines to do.
        The engine reads it, it serializes, and a modulator can reach it -- which is the whole of
        what this array is for until the insert exists.
    */
    static inline juce::String harmonicRatioID = "harmonic_ratio";

    /**
        Harmonic `element`'s default frequency ratio: the harmonic series itself. Element is 0-based.

        Exactly `element + 1`, and exact is the operative word -- every integer up to 1024 is exactly
        representable as a float, so `fundamental * (double) ratio` reproduces the `fundamental *
        (h + 1)` the engine computed before this array existed, bit for bit. That is what lets the
        array arrive without changing a single sample.

        @param element The harmonic's 0-based index.
    */
    static float harmonicRatioDefault(const int element)
    {
        return (float) (element + 1);
    }

    /**
        The largest ratio an entry may hold: an octave of headroom above the top partial's default.

        A stretched or inharmonic series needs to place a partial ABOVE its harmonic number, and
        without headroom the top partial could only ever be flattened. The headroom is free -- the
        engine already silences anything past Nyquist, so it polices nothing new.

        **The range is what forces this to be wide, not taste.** The registry clamps generated
        defaults to the entry's range, so anything narrower than the top harmonic number would
        silently collapse every default onto the fundamental and destroy the saw the plugin must
        open on.
    */
    static constexpr float harmonicRatioMax = 2.0f * (float) Constants::harmonicAmount;

    /**
        How many insert blocks the harmonic chain has, and therefore how many elements each of the
        two chain entries below holds.

        Restated here rather than taken from ParameterConfigs::insertBlockCount because the include
        direction is one-way -- this file is included by the automatable tier's own declarations, not
        the reverse -- and because the two counts describe different things that merely happen to
        agree: one is how many parameter blocks exist, the other is how long the topology arrays are.
        A static_assert in HarmonicChainState holds them equal.
    */
    static constexpr int chainSlotCount = 5;

    /**
        Which effect type occupies each insert block, as one entry of chainSlotCount elements.

        An enum indexing the insert library, where **0 means empty** rather than meaning the first
        effect -- so a fresh chain, a reset chain and a chain loaded from a preset that predates any
        given effect all read the same way, with no separate "is occupied" flag to fall out of sync
        with this one.

        Domain state rather than an automatable parameter because it is topology, not a value: what
        occupies a slot is a discrete structural choice a preset must carry, and there is no
        meaningful continuous range between one effect type and another for a host to sweep. This is
        the same argument the patcher's cable graph makes for itself.

        Indexed by BLOCK, not by position. Reordering the chain does not touch this entry at all.
    */
    static inline juce::String chainOccupantID = "osc1_chain_occupant";

    /**
        The largest effect-type index an occupant entry may hold.

        Authored wide rather than derived from the insert library's enum, which is the opposite call
        to the one oscScaleTypeID makes, and deliberately: deriving it would mean this file including
        a header from Generate/, inverting the layering. The reason the scale entry derives its own
        max still applies -- an entry declares one shape and a value outside it is silently clamped
        on load, which would present as an effect the user placed and cannot get back -- so the
        ceiling is set far above any plausible library size instead, and HarmonicInsertType
        static_asserts that it has not been outgrown.
    */
    static constexpr float chainOccupantMax = 63.0f;

    /**
        The block indices in processing order, right to left, as one entry of chainSlotCount elements.

        This is the entire reordering mechanism: element `p` holds which BLOCK is processed at
        position `p`, so dragging a slot permutes this array and rewrites no parameter whatsoever. A
        producer's automation lane points at a block, the block keeps its parameters, and the chain
        still processes in the new order.

        A reader who does not see why the indirection exists will be tempted to remove it and store
        the effect type per position instead. That version is simpler and moves every automation lane
        onto a different effect the first time anything is dragged.

        The invariant is that the array is always a permutation of 0..chainSlotCount-1. A duplicated
        block id would process one effect twice and silently drop another; nothing but the code that
        writes it enforces this, so it is asserted in the tests rather than at the storage layer.
    */
    static inline juce::String chainOrderID = "osc1_chain_order";

    /**
        How many targets an insert block has: volume, phase and ratio.

        The lane count of the target-enable entry below, and the same three the depths and the face's
        three columns are. One number rather than three parallel entries, because they are three
        views of one thing.
    */
    static constexpr int chainTargetCount = 3;

    /** The volume target's lane within a chain-target entry. */
    static constexpr int chainTargetVolumeLane = 0;

    /** The phase target's lane within a chain-target entry. */
    static constexpr int chainTargetPhaseLane = 1;

    /** The ratio target's lane within a chain-target entry. */
    static constexpr int chainTargetRatioLane = 2;

    /**
        Whether each insert block's three targets are engaged, as chainSlotCount elements of stride
        chainTargetCount -- addressed as (block, lane).

        Strided rather than three separate entries because the three are one control group per block:
        a face redraws all three together, and a version counter per target would tell it three times
        that its own row changed. This is exactly what stride is for.

        **Booleans, so domain state rather than automatable parameters** -- the tier rule, and the
        same argument the output module's mute and invert make.

        **Default TRUE, the second exception in this layout after the scale's coarse toggle.** A
        freshly placed effect is already inert, because its depths are zero; defaulting the toggles
        off as well would mean raising a depth did nothing until a second control was found and
        switched, which reads as a broken control rather than as a safety.

        A disengaged target's depth reaches the engine as exactly 0. That is what earns the toggles
        their place over "just set the depth to 0": the DEPTH VALUE survives the A/B.
    */
    static inline juce::String chainTargetEnableID = "osc1_chain_target_enable";

    /** Whether each insert block's remap delays harmonics by whole cycles instead of wrapping its phase, as chainSlotCount elements. */
    static inline juce::String chainPhaseCyclesID = "osc1_chain_phase_cycles";

    /** Whether each insert block is bypassed, as chainSlotCount elements. */
    static inline juce::String chainBypassID = "osc1_chain_bypass";

    /** Each block's menu choices, chainSlotCount elements of stride chainOptionLanes, cleared by a removal. */
    static inline juce::String chainOptionsID = "osc1_chain_options";

    /** How many menu choices a block stores: type and slope lanes. */
    static constexpr int chainOptionLanes = 2;

    /** The largest value one menu choice may store. */
    static constexpr float chainOptionMax = 31.0f;

    /**
        The largest number of control points one insert block's remap curve may hold.

        An authored ceiling, not a limit anything derives: the entry is allocated once at
        construction like every other, so the maximum has to be wide enough for the most detailed
        curve anyone will draw and every block pays the sixteen points regardless of how many it
        uses. Sixteen is a starting point rather than a measured number -- the freehand alternative
        that would have needed 512 was rejected precisely so this could stay small.
    */
    static constexpr int insertCurveMaxPoints = 16;

    /** The most points any drawable curve may hold, and so the storage every DrawableCurve carries. */
    static constexpr int curveMaxPoints = 32;

    /** The three lanes every curve entry uses: position, value, and the bend of the segment leaving the point. */
    static constexpr int curveLaneCount = 3;
    static constexpr int curveXLane     = 0;
    static constexpr int curveYLane     = 1;
    static constexpr int curveShapeLane = 2;

    static_assert(insertCurveMaxPoints <= curveMaxPoints,
                  "an entry cannot declare more points than a DrawableCurve can hold");

    /** How many floats one curve point is: its position, its value and the bend leaving it. */
    static constexpr int insertCurveLaneCount = curveLaneCount;

    /** The lane holding a point's position along the curve's own 0..1 axis. */
    static constexpr int insertCurveXLane = curveXLane;

    /** The lane holding what that position evaluates to, also 0..1. */
    static constexpr int insertCurveYLane = curveYLane;

    /**
        The lane holding the bend of the segment LEAVING this point, as an EnvelopeCurve shape.

        A shape per point rather than a separate per-segment array, because a segment is identified
        by the point it starts at and there is always exactly one fewer segment than points. The
        last point's shape lane is therefore never read; it is stored, defaulted and ignored.
    */
    static constexpr int insertCurveShapeLane = curveShapeLane;

    /**
        How many points a curve starts life with: the two pinned endpoints and nothing between them.

        The minimum a curve can hold at all, so a fresh remap opens on a straight line the user adds
        to rather than on fifteen handles they have to clear first.
    */
    static constexpr int insertCurveDefaultPoints = 2;

    /**
        What a fresh curve reads at every position.

        One, because that is the value that leaves the VOLUME target untouched -- the curve
        multiplies a harmonic's volume, so a flat curve at one is a multiplication by one. Volume is
        the target a remap is reached for first, and the alternative neutral values cannot all be
        satisfied at once: the phase target offsets rather than multiplies and is neutral at zero,
        and the ratio target maps the curve exponentially and is neutral at its MIDDLE. Only one of
        the three can own the default, and this is the one that does.

        Nothing is broken by the other two disagreeing with it, because a freshly placed effect
        holds all three depths at zero -- so the default curve is inert on every target until a
        depth is raised, and the choice only decides which target stays inert once one is.
    */
    static inline float insertCurveDefaultValue = 1.0f;

    /**
        The bend a fresh curve's every segment carries: a straight line.

        Authored as a literal rather than taken from EnvelopeCurve::linear, because this file is the
        parameter tier and reaching into Modulation/ from here would be the first upward include in
        Core/. The two must agree, and DrawableCurve -- which includes both -- static_asserts that they
        do, so the duplication cannot drift silently.
    */
    static constexpr float insertCurveDefaultShape = 0.5f;

    /**
        The ID of block `block`'s remap curve. Block is 0-based.

        One entry per BLOCK, not one shared entry with a block lane, and the reason is the active
        count: it is a per-entry number, so two blocks sharing an entry could not hold curves of
        different lengths. Separate entries also give each block its own version counter, so editing
        one block's curve does not tell the other four's editors to repaint -- the same argument that
        keeps the harmonic volume and phase arrays apart.

        Counts blocks from one in the ID where code counts from zero, exactly as the automatable
        tier's own insert IDs do. Domain state rather than an automatable parameter because it is
        array data: sixteen points of three lanes is 48 values a host has no use for as automation
        lanes, and the per-target DEPTHS are the automatable surface a producer actually wants.

        @param block The block's 0-based index.
    */
    static juce::String insertCurveID(const int block)
    {
        return "osc1_ins" + juce::String(block + 1) + "_curve";
    }

    /**
        One lane of one point of a fresh curve.

        Points past the first two are parked ON the last endpoint rather than spread across the
        axis, so that if a count ever arrives claiming more points than a fresh curve has -- a preset
        from a build with a different maximum -- what it names is still sorted, still flat and still
        neutral rather than a shape nobody drew.

        @param element The point's 0-based index.
        @param lane    Which of the three lanes is being asked for.
    */
    static float insertCurveDefault(const int element, const int lane)
    {
        if (lane == insertCurveXLane)
            return element == 0 ? 0.0f : 1.0f;

        if (lane == insertCurveYLane)
            return insertCurveDefaultValue;

        return insertCurveDefaultShape;
    }

    //==============================================================================
    // The drawable LFO's seven entries. Domain state rather than automatable parameters for the
    // reason the harmonic arrays are: a curve is 96 values a host has no use for as automation
    // lanes, and the four settings beside it are structural choices rather than quantities to
    // sweep. Its RATE is the one thing a producer automates, and that lives in the parameter tier.

    /**
        The LFO's drawn shape, addressed as (point, lane) exactly like an insert block's curve.

        Its own entry rather than a lane of a shared one, for the same reason each insert block owns
        its curve: a version counter per entry is what lets an editor redraw on its own curve moving
        without every other curve's editor repainting too.
    */
    static inline juce::String lfo1CurveID = "lfo1Curve";

    /** Which of the four LfoTimebase values counts this LFO's rate. */
    static inline juce::String lfo1TimebaseID = "lfo1Timebase";

    /** Which of the four LfoTrigger values decides where this LFO's phase starts. */
    static inline juce::String lfo1TriggerID = "lfo1Trigger";

    /** An index into LfoTiming::divisionQuarters, read only by the three synced timebases. */
    static inline juce::String lfo1DivisionID = "lfo1Division";

    /** How many equal steps the curve editor's grid divides the phase axis into. */
    static inline juce::String lfo1GridXID = "lfo1GridX";

    /** How many equal steps that grid divides the value axis into. */
    static inline juce::String lfo1GridYID = "lfo1GridY";

    /** Whether a drag in the LFO's curve editor lands on that grid. */
    static inline juce::String lfo1SnapID = "lfo1Snap";

    /** LFO `instance`'s ID for `name`, 0-based. */
    static juce::String lfoEntryID(const int instance, const char* name)
    {
        return "lfo" + juce::String(instance + 1) + name;
    }

    /** LFO `instance`'s entry IDs, 0-based, so instance 0 is the lfo1 ID above. */
    static juce::String lfoCurveID(const int instance)    { return lfoEntryID(instance, "Curve"); }
    static juce::String lfoTimebaseID(const int instance) { return lfoEntryID(instance, "Timebase"); }
    static juce::String lfoTriggerID(const int instance)  { return lfoEntryID(instance, "Trigger"); }
    static juce::String lfoDivisionID(const int instance) { return lfoEntryID(instance, "Division"); }
    static juce::String lfoGridXID(const int instance)    { return lfoEntryID(instance, "GridX"); }
    static juce::String lfoGridYID(const int instance)    { return lfoEntryID(instance, "GridY"); }
    static juce::String lfoSnapID(const int instance)     { return lfoEntryID(instance, "Snap"); }

    /** Mod Wheel `instance`'s remap curve, 0-based, wheel position in and modulation out as (point, lane) like the LFO's; the first keeps its saved name. */
    static juce::String modWheelCurveID(const int instance)
    {
        return instance == 0 ? juce::String("modWheelCurve") : "modWheel" + juce::String(instance + 1) + "Curve";
    }

    /** How many points the LFO's curve may hold, which is the shared type's whole capacity. */
    static constexpr int lfo1CurveMaxPoints = curveMaxPoints;

    /** The grid a fresh LFO starts on: sixteen steps across the phase, eight up the value. */
    static constexpr int lfo1GridXDefault = 16;
    static constexpr int lfo1GridYDefault = 8;

    /**
        The coarsest and finest grids either axis may be set to.

        One shared pair rather than one per axis: the two axes divide different things -- a phase and
        a value -- but a grid is a count of equal steps either way, and two ranges that could differ
        would be two numbers to keep in step for no gain.
    */
    static constexpr int lfo1GridMin = 1;
    static constexpr int lfo1GridMax = 64;

    /** The division a fresh LFO starts on, an index into LfoTiming::divisionQuarters -- 1/4. */
    static constexpr int lfo1DivisionDefault = 4;

    /**
        The largest number the division entry may hold, which is the frozen table's last index.

        Authored rather than taken from LfoTiming, because this file is the parameter tier and
        reaching up into Modulation/ from here would be the first upward include in Core/. The two
        must agree, and LfoTiming static_asserts that they do.
    */
    static constexpr float lfo1DivisionMax = 6.0f;

    /** The largest number the timebase entry may hold: LfoTimebase::BeatTriplet. Authored for the same reason. */
    static constexpr float lfo1TimebaseMax = 3.0f;

    /** The largest number the trigger entry may hold: LfoTrigger::Envelope. Authored for the same reason. */
    static constexpr float lfo1TriggerMax = 3.0f;

    /** How many points a fresh LFO curve has live: the two pinned endpoints of its rising ramp. */
    static constexpr int lfo1CurveDefaultPoints = 2;

    /**
        One lane of one point of a fresh LFO curve: a rising ramp from zero up to one.

        A ramp rather than a flat line, for the same reason AhdsrEnvelope's Settings default to an
        audible envelope: a modulator that does nothing on first assignment reads as broken. Rising
        rather than falling because a fresh assignment should start at the base value and move away
        from it, which is what a depth reads as. Points past the first two are parked on the last
        endpoint, exactly as an insert curve's are, so a foreign active count still names a sorted
        curve.

        @param element The point's 0-based index.
        @param lane    Which of the three lanes is being asked for.
    */
    static float lfo1CurveDefault(const int element, const int lane)
    {
        if (lane == curveXLane)
            return element == 0 ? 0.0f : 1.0f;

        if (lane == curveYLane)
            return element == 0 ? 0.0f : 1.0f;

        return insertCurveDefaultShape;
    }

    /**
        The one entry holding every modulation assignment, addressed as (index, lane).

        ONE entry rather than one per modulator, because an assignment is a pair and neither half owns
        it: a list per source could not answer "what drives this target" without walking every list,
        and a list per target could not answer "what does this modulator drive" without walking every
        other. One flat array answers both with one walk, and gives the whole system one version
        counter for the audio thread to notice a change on.

        Domain state rather than automatable parameters for the reason the harmonic arrays are: 128
        assignments of five lanes is 640 values a host has no use for as automation lanes, and what a
        producer actually wants to automate is each assignment's DEPTH, reached through the modulator's
        own controls.
    */
    static inline juce::String modAssignmentID = "modAssignments";

    /** How many floats one assignment is: its source, its target, its depth and its two flags. */
    static constexpr int modAssignmentLaneCount = 5;

    /** The lane holding which modulator drives it, as a ModulationSourceId number. */
    static constexpr int modAssignmentSourceLane = 0;

    /** The lane holding which value it drives, as a ModTarget number. */
    static constexpr int modAssignmentTargetLane = 1;

    /** The lane holding the signed depth, in the target's own normalised space, -1..1. */
    static constexpr int modAssignmentDepthLane = 2;

    /** The lane holding whether the source is read bipolar: 0 unipolar, 1 bipolar. */
    static constexpr int modAssignmentBipolarLane = 3;

    /** The lane holding whether the assignment is live: 0 bypassed, 1 live. */
    static constexpr int modAssignmentEnabledLane = 4;

    /**
        The widest number a lane must hold, which is the largest depth target number.

        Authored rather than taken from ModulationTargets.h, because this file is the parameter tier
        and reaching up into Modulation/ from here would be the first upward include in Core/. The
        two must agree, and ModulationTargets static_asserts that they do.
    */
    static constexpr float modAssignmentLaneMax = 4194304.0f;

    /**
        The Mod Matrix strips: one element per modulated target, holding that target's amount and bypass.

        A contiguous prefix like the assignments, and an element exists exactly while its target has an assignment.
    */
    static inline juce::String modStripID = "modStrips";

    /** How many floats one strip is: its target, its amount and its bypass. */
    static constexpr int modStripLaneCount = 3;

    /** The lane holding which value the strip belongs to, as a ModTarget number. */
    static constexpr int modStripTargetLane = 0;

    /** The lane holding the strip's amount, 0..1, which multiplies every depth on it. */
    static constexpr int modStripAmountLane = 1;

    /** The lane holding whether the strip is bypassed: 0 live, 1 bypassed. */
    static constexpr int modStripBypassLane = 2;

    /** Which modulators the patch holds, as ModulationSourceId values in creation order; the amp envelope is never listed. */
    static inline juce::String modulatorOrderID = "modulatorOrder";

    /** Every LFO, every envelope and every Mod Wheel. */
    static constexpr int modulatorOrderCapacity = 2 * Constants::modulatorInstanceCap + Constants::modWheelInstanceCap;

    /**
        The complete entry set, in the order the registry allocates it.

        This is the single place the layout exists. The registry calls it once from its constructor
        and never again, so an entry added here is an entry the whole plugin has, and an entry absent
        here cannot be reached by any handle.

        Allocates -- a vector of declarations, each holding a String and a std::function. Message
        thread, at construction time only; never call it from the audio thread.
    */
    static std::vector<EntryDeclaration> createEntryDeclarations()
    {
        // One shared generator rather than a lambda per entry: every boolean here defaults to false,
        // and repeating the lambda would let two of them drift apart for no reason.
        const DefaultGenerator alwaysFalse = [](int, int) { return 0.0f; };

        // Arithmetically identical to alwaysFalse and deliberately a second name, because the three
        // entries below it serves are enums whose default is index 0 rather than booleans that are
        // false. Sharing the boolean-named one would make every future reader check whether an enum
        // entry had been given the wrong generator by mistake.
        const DefaultGenerator alwaysZero = [](int, int) { return 0.0f; };

        // The first entry in the layout that defaults to on. Named rather than inlined so the one
        // place the exception exists is visible beside the two that do not.
        const DefaultGenerator alwaysTrue = [](int, int) { return 1.0f; };

        // Forwards rather than restating the formula: the harmonic editor needs the same number for
        // a bar's double-click reset, and two copies of a series described as "standard" would be
        // exactly the pair that drifts.
        const DefaultGenerator sawSeries = [](const int element, int) { return harmonicVolumeDefault(element); };

        // Forwards for the same reason sawSeries does: the harmonic editor needs this number for a
        // bar's double-click reset target.
        const DefaultGenerator alternatingPhase = [](const int element, int) { return harmonicPhaseDefault(element); };

        // Forwards for the same reason the two above do.
        const DefaultGenerator harmonicSeries = [](const int element, int) { return harmonicRatioDefault(element); };

        // The identity permutation: block b starts at position b, so a fresh chain processes in
        // block order and the order list is invisible until something is dragged.
        const DefaultGenerator identityOrder = [](const int element, int) { return (float) element; };

        // Derived from the model rather than authored, for the same reason the scale entry's own max
        // is: a collection added later with more rotations than any existing one must not fall
        // outside the declared range and be clamped on load, which would present as a rotation the
        // user can select and never get back.
        float widestRotation = 0.0f;

        for (int scale = MusicalScale::Off; scale <= MusicalScale::WholeTone; ++scale)
            widestRotation = std::max(widestRotation,
                                      (float) (MusicalScale::modeCount((MusicalScale::Scale) scale) - 1));

        // The one generator that reads its lane, because a curve point's three lanes hold three
        // different kinds of number. Forwards rather than restating them, for the same reason the
        // three harmonic generators above do.
        const DefaultGenerator flatCurve = [](const int element, const int lane)
        {
            return insertCurveDefault(element, lane);
        };

        // Forwards for the same reason flatCurve does: the LFO's card needs this shape for a curve's
        // double-click reset, and two copies of "a rising ramp" would be the pair that drifts.
        const DefaultGenerator risingRamp = [](const int element, const int lane)
        {
            return lfo1CurveDefault(element, lane);
        };

        // Three one-line generators rather than one shared helper taking the constant, because a
        // DefaultGenerator is called with (element, lane) and a factory that captured a value would
        // read as if the value varied with them.
        const DefaultGenerator defaultDivision = [](int, int) { return (float) lfo1DivisionDefault; };
        const DefaultGenerator defaultGridX    = [](int, int) { return (float) lfo1GridXDefault; };
        const DefaultGenerator defaultGridY    = [](int, int) { return (float) lfo1GridYDefault; };
        const DefaultGenerator defaultBendRange = [](int, int) { return (float) keyboardBendRangeDefault; };
        const DefaultGenerator defaultVoiceCount = [](int, int) { return (float) voiceCountDefault; };

        // The amount lane defaults to full, so a reset strip and a double-clicked amount field both read 100 %.
        const DefaultGenerator stripDefault = [](int, const int lane) { return lane == modStripAmountLane ? 1.0f : 0.0f; };

        // Slot 0 alone, so a fresh patch holds the one generator it always has.
        const DefaultGenerator firstSlotHeld = [](const int element, int) { return element == 0 ? 1.0f : 0.0f; };

        std::vector<EntryDeclaration> declarations {
            { ParameterScope::Global, generatorRosterID, Kind::Bool,
              Constants::generatorSlotCount, 1, 0.0f, 1.0f, firstSlotHeld },

            { ParameterScope::Oscillator1, oscScaleKeyID, Kind::Enum,
              1, 1, 0.0f, (float) Constants::semitonesPerOctave - 1.0f, alwaysZero },
            { ParameterScope::Oscillator1, oscScaleTypeID, Kind::Enum,
              1, 1, 0.0f, (float) MusicalScale::WholeTone, alwaysZero },
            { ParameterScope::Oscillator1, oscScaleModeID,       Kind::Enum, 1, 1, 0.0f, widestRotation, alwaysZero },
            { ParameterScope::Oscillator1, oscScaleCoarseID,     Kind::Bool, 1, 1, 0.0f, 1.0f, alwaysTrue },
            { ParameterScope::Oscillator1, oscScaleFreqOffsetID, Kind::Bool, 1, 1, 0.0f, 1.0f, alwaysTrue },

            { ParameterScope::Global, keyboardScaleKeyID, Kind::Enum,
              1, 1, 0.0f, (float) Constants::semitonesPerOctave - 1.0f, alwaysZero, -1, false },
            { ParameterScope::Global, keyboardScaleTypeID, Kind::Enum,
              1, 1, 0.0f, (float) MusicalScale::WholeTone, alwaysZero, -1, false },
            { ParameterScope::Global, keyboardScaleModeID, Kind::Enum, 1, 1, 0.0f, widestRotation, alwaysZero, -1, false },

            { ParameterScope::Global, keyboardBendUpID,   Kind::Int, 1, 1, 0.0f, (float) keyboardBendRangeMax, defaultBendRange },
            { ParameterScope::Global, keyboardBendDownID, Kind::Int, 1, 1, 0.0f, (float) keyboardBendRangeMax, defaultBendRange },

            { ParameterScope::Global, voiceCountID, Kind::Int, 1, 1, 1.0f, (float) Constants::maxVoices, defaultVoiceCount },
            { ParameterScope::Global, legatoID,     Kind::Bool, 1, 1, 0.0f, 1.0f, alwaysFalse },
            { ParameterScope::Global, glideOverlapID, Kind::Bool, 1, 1, 0.0f, 1.0f, alwaysTrue },
            { ParameterScope::Global, glideScaledID,  Kind::Bool, 1, 1, 0.0f, 1.0f, alwaysFalse },

            // One declared range covers all five lanes, which is why it is as wide as the largest
            // target number rather than as wide as any lane actually needs. The depth lane's real
            // range is -1..1 and the router clamps it there on the way in; the two flag lanes are
            // 0 or 1. Nothing reads a lane it did not write, so the surplus range costs only the
            // clamping a narrower one would have done for free.
            //
            // A default active count of ZERO, unlike every other variable-length entry: a fresh
            // plugin has no assignments, and the live ones are kept a contiguous prefix so the
            // count is the whole list.
            { ParameterScope::Modulation, modAssignmentID, Kind::Float,
              Constants::maxModulationAssignments, modAssignmentLaneCount,
              -modAssignmentLaneMax, modAssignmentLaneMax, alwaysZero, 0 },

            // As wide as the assignments' range because its target lane holds a target number, and it never holds more
            // strips than there are assignments.
            { ParameterScope::Modulation, modStripID, Kind::Float,
              Constants::maxModulationAssignments, modStripLaneCount,
              -modAssignmentLaneMax, modAssignmentLaneMax, stripDefault, 0 },

            { ParameterScope::Modulation, modulatorOrderID, Kind::Int, modulatorOrderCapacity, 1, 0.0f, 31.0f, alwaysZero, 0 }
        };

        for (int instance = 0; instance < Constants::modWheelInstanceCap; ++instance)
            declarations.push_back({ ParameterScope::Modulation, modWheelCurveID(instance), Kind::Float,
                                     lfo1CurveMaxPoints, curveLaneCount, 0.0f, 1.0f, risingRamp, lfo1CurveDefaultPoints });

        for (int instance = 0; instance < Constants::modulatorInstanceCap; ++instance)
        {
            declarations.push_back({ ParameterScope::Modulation, lfoCurveID(instance), Kind::Float,
                                     lfo1CurveMaxPoints, curveLaneCount, 0.0f, 1.0f, risingRamp, lfo1CurveDefaultPoints });

            declarations.push_back({ ParameterScope::Modulation, lfoTimebaseID(instance), Kind::Enum, 1, 1, 0.0f, lfo1TimebaseMax, alwaysZero });
            declarations.push_back({ ParameterScope::Modulation, lfoTriggerID(instance),  Kind::Enum, 1, 1, 0.0f, lfo1TriggerMax,  alwaysZero });
            declarations.push_back({ ParameterScope::Modulation, lfoDivisionID(instance), Kind::Enum, 1, 1, 0.0f, lfo1DivisionMax, defaultDivision });

            declarations.push_back({ ParameterScope::Modulation, lfoGridXID(instance), Kind::Int,
                                     1, 1, (float) lfo1GridMin, (float) lfo1GridMax, defaultGridX, -1, false });
            declarations.push_back({ ParameterScope::Modulation, lfoGridYID(instance), Kind::Int,
                                     1, 1, (float) lfo1GridMin, (float) lfo1GridMax, defaultGridY, -1, false });

            declarations.push_back({ ParameterScope::Modulation, lfoSnapID(instance), Kind::Bool, 1, 1, 0.0f, 1.0f, alwaysFalse, -1, false });
        }

        for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
        {
            const auto scope = oscillatorScope(generator);

            const auto declare = [&](const juce::String& id, const Kind kind, const int elementCount, const int stride,
                                     const float rangeMax, const DefaultGenerator& defaultGenerator)
            {
                declarations.push_back({ scope, generatorEntryID(generator, id), kind, elementCount, stride,
                                         0.0f, rangeMax, defaultGenerator });
            };

            declare(oscMuteID,     Kind::Bool, 1, 1, 1.0f, alwaysFalse);
            declare(oscPolarityID, Kind::Bool, 1, 1, 1.0f, alwaysFalse);
            declare(oscHardClipID, Kind::Bool, 1, 1, 1.0f, alwaysFalse);
            declare(oscSoftClipID, Kind::Bool, 1, 1, 1.0f, alwaysFalse);
            declare(oscAmpEnvID,   Kind::Bool, 1, 1, 1.0f, alwaysTrue);

            declare(harmonicVolumeID, Kind::Float, Constants::harmonicAmount, 1, 1.0f, sawSeries);
            declare(harmonicPhaseID,  Kind::Float, Constants::harmonicAmount, 1, 1.0f, alternatingPhase);
            declare(harmonicRatioID,  Kind::Float, Constants::harmonicAmount, 1, harmonicRatioMax, harmonicSeries);

            declare(chainOccupantID,     Kind::Enum, chainSlotCount, 1, chainOccupantMax, alwaysZero);
            declare(chainOrderID,        Kind::Int,  chainSlotCount, 1, (float) chainSlotCount - 1.0f, identityOrder);
            declare(chainTargetEnableID, Kind::Bool, chainSlotCount, chainTargetCount, 1.0f, alwaysTrue);
            declare(chainPhaseCyclesID,  Kind::Bool, chainSlotCount, 1, 1.0f, alwaysZero);
            declare(chainBypassID,       Kind::Bool, chainSlotCount, 1, 1.0f, alwaysZero);
            declare(chainOptionsID,      Kind::Int,  chainSlotCount, chainOptionLanes, chainOptionMax, alwaysZero);

            // Appended in a loop rather than written out five times, because the only thing that varies
            // between them is the block number in the ID -- the same call the automatable tier's forty
            // insert parameters make, and for the same reason: one loop cannot paste the wrong ID beside
            // the wrong block.
            for (int block = 0; block < chainSlotCount; ++block)
                declarations.push_back({ scope, generatorEntryID(generator, insertCurveID(block)), Kind::Float,
                                         insertCurveMaxPoints, insertCurveLaneCount, 0.0f, 1.0f,
                                         flatCurve, insertCurveDefaultPoints });
        }

        const DefaultGenerator ownSlotCable = [](const int generator, int) { return (float) (1 << generator); };
        const DefaultGenerator soloUnison = [](int, const int lane)
        {
            switch (lane)
            {
                case MixConfigs::unisonCountLane:  return MixConfigs::unisonCountDefault;
                case MixConfigs::unisonDetuneLane: return MixConfigs::unisonDetuneDefault;
                case MixConfigs::unisonBlendLane:  return MixConfigs::unisonBlendDefault;
                default:                           return MixConfigs::unisonSpreadDefault;
            }
        };

        const DefaultGenerator unisonRangeDefault = [](int, int) { return (float) MixConfigs::unisonRangeDefault; };

        declarations.push_back({ ParameterScope::Mix, MixConfigs::generatorCablesID, Kind::Int,
                                 Constants::generatorSlotCount, 1, 0.0f, 255.0f, ownSlotCable });
        declarations.push_back({ ParameterScope::Mix, MixConfigs::cellModeID, Kind::Enum,
                                 MixConfigs::cellCount, 1, 0.0f, (float) ModulationMode::RM, alwaysZero });
        declarations.push_back({ ParameterScope::Mix, MixConfigs::unisonID, Kind::Float,
                                 MixConfigs::cellCount, MixConfigs::unisonLaneCount, 0.0f, MixConfigs::unisonLaneMax, soloUnison });
        declarations.push_back({ ParameterScope::Mix, MixConfigs::unisonStyleID, Kind::Enum,
                                 MixConfigs::cellCount, 1, 0.0f, (float) UnisonStyle::Tight, alwaysZero });
        declarations.push_back({ ParameterScope::Mix, MixConfigs::unisonSpacingID, Kind::Enum,
                                 MixConfigs::cellCount, 1, 0.0f, (float) UnisonSpacing::Random, alwaysZero });
        declarations.push_back({ ParameterScope::Mix, MixConfigs::unisonRangeID, Kind::Int, MixConfigs::cellCount, 1,
                                 (float) MixConfigs::unisonRangeMin, (float) MixConfigs::unisonRangeMax, unisonRangeDefault });
        declarations.push_back({ ParameterScope::Mix, MixConfigs::channelMuteID, Kind::Bool,
                                 Constants::outputBusCount, 1, 0.0f, 1.0f, alwaysFalse });
        declarations.push_back({ ParameterScope::Mix, MixConfigs::channelSoloID, Kind::Bool,
                                 Constants::outputBusCount, 1, 0.0f, 1.0f, alwaysFalse });

        for (const auto& spec : EffectConfigs::entrySpecs())
            declarations.push_back({ ParameterScope::Effects, spec.id, (Kind) spec.kind, spec.elementCount,
                                     spec.stride, spec.rangeMin, spec.rangeMax, spec.defaultGenerator,
                                     spec.defaultActiveCount, spec.countsAsEdit });

        return declarations;
    }
};
