# Modulation set, plan 2 — The modulation substrate, headless

The router, its frozen target list and its assignment store land with no consumer and no pixel
depending on them, which is the last point at which a wrong substrate is cheap.

---

## Status

- **Position in the set:** plan 2 of 6, and this one is **FINISHED**.
- **Last completed:** Chapter 6, the last.
- **Next:** plan 3, consumer rewiring.
- **Drift:** none found in `src/`. Two deviations from the plan's own snippets, both to honour a settled
  convention: the four insert helpers and the two strides are static members of a `ModulationTargets`
  class with a deleted constructor rather than free functions, so plan 5's call sites read
  `ModulationTargets::insertDepthVolumeTarget(block)`; and `DomainStateRegistryTests`' entry-count case
  was updated in Chapter 1, since it asserts the layout's size. `ModulatedRead::valueFor()` also guards
  a null `base`, so a read for a target with no binding yet -- every `Lfo1_*` until plan 4 -- answers
  zero rather than faulting.
- **Chapter 4 deviations:** the resolved, count and published tables are allocated in the CONSTRUCTOR
  rather than in `prepare()`, since a resize would leave an already-resolved consumer holding freed
  memory; a domain-state target's base is a router-owned mirror refreshed per block rather than a
  pointer into `DomainStateRegistry`, whose storage stays private; and the per-target assignment
  counts and the driven-target list are rebuilt when the assignment list changes rather than per
  chunk, so a row is seeded rather than zeroed and nothing has to clear one that stopped being driven.
- **Chapter 5 note:** two sources over 59 bound targets make 118 distinct pairs, which is below the
  128-slot cap, so the refusal case takes the count to the cap directly rather than through
  `assign()` -- a repeat pair adjusts instead of consuming a slot, so the list cannot be filled
  that way until a third source exists.
- **Testing cap:** this plan takes the unit-test suite from 39 files to 41, past the cap the six testing
  rules set. Both fall under rule 1's "logic with a right answer independent of the implementation" --
  the frozen numbering contract, and the router's accumulation arithmetic.

---

## Files to be touched

| File | What happens |
|---|---|
| `src/Core/Util/Constants.h` | Chunk size and assignment cap added. |
| `src/Modulation/ModulationTargets.h` | New — the frozen target list. |
| `src/Modulation/ModulatedRead.h` | New — the cached route a consumer holds. |
| `src/Modulation/ModulationSource.h/.cpp` | New — what a modulator implements. |
| `src/Modulation/ModulationRouter.h/.cpp` | New — the router itself. |
| `src/Core/Parameters/DomainStateConfigs.h` | The assignment entry declared. |
| `src/Core/Parameters/ParameterScope.h` | Comment updated: `Modulation` now also owns the wiring. |
| `src/Tests/UnitTests/ModulationTargetsTests.cpp` | New. |
| `src/Tests/UnitTests/ModulationRouterTests.cpp` | New. |
| `docs/human-documentation/src/Modulation/**` | Four new docs. |
| `docs/structure.md`, `docs/conventions.md`, `docs/glossary.md` | Updated. |

---

## Chapter 1 — Constants and the assignment entry

The two bounds and the store the whole system hangs off.

- [x] Add to `Constants.h`:

```cpp
    /**
        How many samples a modulator advances at once, and so the granularity every modulated value
        moves at.

        A fixed grid rather than the host's block, and the difference is the whole point: the grid is
        anchored to a render counter, so a preset renders bit-identically at any buffer size and a
        null-test baseline stays valid across hosts. Advancing once per host block would make the
        baseline true only for the block size it was recorded at.

        Set to 1 to obtain genuinely sample-accurate modulation, which is what this number exists to
        make measurable rather than to approximate: nothing in the router assumes a chunk longer than
        one sample, so lowering it changes cost and not behaviour.

        32 samples is 0.7 ms at 44.1 kHz, below the zipper threshold for every control-rate source.
    */
    static constexpr int modulationChunkSamples = 32;

    /**
        How many modulation assignments may exist at once, across every modulator and every target.

        A pre-allocated bound in the same family as the oscillator, modulator and effect slot counts:
        the assignments live in one fixed-size domain-state entry, so this is its element count and
        the ceiling a "no free assignment slot" refusal reports against.
    */
    static constexpr int maxModulationAssignments = 128;
```

- [x] Add the assignment entry's constants to `DomainStateConfigs.h`:

```cpp
    /** The one entry holding every modulation assignment, addressed as (index, lane). */
    static inline juce::String modAssignmentID = "modAssignments";

    /** The five lanes one assignment occupies. */
    static constexpr int modAssignmentLaneCount   = 5;
    static constexpr int modAssignmentSourceLane  = 0;   // which modulator drives it, a ModulationSourceId
    static constexpr int modAssignmentTargetLane  = 1;   // which value it drives, a ModTarget number
    static constexpr int modAssignmentDepthLane   = 2;   // signed depth in the target's normalised space, -1..1
    static constexpr int modAssignmentBipolarLane = 3;   // 0 unipolar, 1 bipolar
    static constexpr int modAssignmentEnabledLane = 4;   // 0 bypassed, 1 live

    /** The widest number a lane must hold, which is the largest declared ModTarget. */
    static constexpr float modAssignmentLaneMax = 4096.0f;
```

- [x] Declare the entry in the declarations list, scoped to `Modulation`:

```cpp
            { ParameterScope::Modulation, modAssignmentID, Kind::Float,
              Constants::maxModulationAssignments, modAssignmentLaneCount,
              -modAssignmentLaneMax, modAssignmentLaneMax, alwaysZero, 0 },
```

- [x] Note in the declaration's comment that the depth lane's real range is −1..1 and the wider declared range exists because one entry declares one range for all five lanes.
- [x] Update `ParameterScope::Modulation`'s comment: the dock owns the modulators and their wiring, so its Init clears every assignment while the generator's Init leaves them alone.
- [x] Run `python scripts/run_unit_tests.py --filter DomainStateRegistryTests` and `--filter InitPresetTests`.
- [x] Commit.

---

## Chapter 2 — The frozen target list

A stored target number outlives the build that wrote it, so the numbering is authored once and never reused.

- [x] Create `src/Modulation/ModulationTargets.h`:

```cpp
/**
    Every value the modulation router can drive, and the number each one is stored as.

    **These numbers are frozen.** An assignment is serialized as its target's number, so reusing or
    renumbering one silently repoints saved patches at a different control. New targets append; a
    removed target's number is retired and never handed out again. Nothing derives a number from
    declaration order, parameter order or a hash, precisely so that none of those becomes load-bearing.

    The gaps are deliberate: each family owns a block with room to grow, so adding a pitch parameter
    does not push the insert numbers along.

    A target names a whole value, never one element of an array. The harmonic arrays are deliberately
    absent and will stay absent -- harmonic-domain modulation reaches them through the insert slots'
    own parameters, which act as the intermediary, because a target per partial would exhaust
    Constants::maxModulationAssignments almost immediately.
*/
enum class ModTarget : int
{
    None = 0,

    // -- Oscillator 1, tuning (block 1) --
    Osc1_Octave           = 1,
    Osc1_Semitone         = 2,
    Osc1_Cent             = 3,
    Osc1_CoarsePitch      = 4,
    Osc1_FrequencyOffset  = 5,

    // -- Oscillator 1, harmonic basics (block 2) --
    Osc1_HarmonicPhase     = 16,
    Osc1_HarmonicRandomize = 17,
    Osc1_HarmonicCount     = 18,

    // -- Oscillator 1, output module (block 3) --
    Osc1_OutputVolume   = 32,
    Osc1_OutputMute     = 33,
    Osc1_OutputPolarity = 34,

    // -- The anchor amplitude envelope's own parameters (block 4) --
    AmpEnv_Attack         = 48,
    AmpEnv_Hold           = 49,
    AmpEnv_Decay          = 50,
    AmpEnv_Sustain        = 51,
    AmpEnv_Release        = 52,
    AmpEnv_AttackTension  = 53,
    AmpEnv_DecayTension   = 54,
    AmpEnv_ReleaseTension = 55,

    // -- LFO 1's own parameters (block 5) --
    Lfo1_Rate     = 64,
    Lfo1_Timebase = 65,

    // -- Oscillator 1's insert blocks (block 6), eight numbers per block --
    Osc1_InsertBase = 128
};

/** The stride between two insert blocks' target numbers, wide enough for the eleven each holds. */
static constexpr int insertTargetStride = 16;

/** Where one insert block's own five parameters start, relative to its depth targets. */
static constexpr int insertParamTargetOffset = 3;
```

- [x] Add the three insert helpers below the enum, each `constexpr` and each documented with its block's meaning:

```cpp
[[nodiscard]] constexpr ModTarget insertDepthVolumeTarget(int block);
[[nodiscard]] constexpr ModTarget insertDepthPhaseTarget(int block);
[[nodiscard]] constexpr ModTarget insertDepthRatioTarget(int block);
[[nodiscard]] constexpr ModTarget insertParamTarget(int block, int index);
```

- [x] Add the source identity in the same header, frozen for the same reason:

```cpp
/**
    Which modulator an assignment comes from, stored the same way and frozen for the same reason.

    Slot-numbered from the start even though only two exist, because renumbering breaks saved patches.
*/
enum class ModulationSourceId : int
{
    None    = 0,
    AmpEnv  = 1,
    Lfo1    = 2
};
```

- [x] Write `ModulationTargetsTests.cpp` asserting that no two enumerators share a number, that every insert helper stays inside its block, and that `insertParamTarget(4, 4)` is the largest number the list produces.
- [x] Run `python scripts/run_unit_tests.py --filter ModulationTargetsTests`.
- [x] Commit.

---

## Chapter 3 — `ModulatedRead` and `ModulationSource`

The two small interfaces the router sits between.

- [x] Create `src/Modulation/ModulatedRead.h`:

```cpp
/**
    One consumer's cached route to a modulated value: where the base lives, where the resolved value
    lives, and whether anything is driving it.

    Cached once and held forever, exactly like the std::atomic<float>* pointers OvertoneEngine already
    keeps -- every address here is fixed for the router's lifetime, so nothing has to be re-resolved
    when an assignment is created or removed.

    **The branch is deliberate and is the cheap half of the design.** An unmodulated target costs one
    relaxed load and one predictable compare, which is what keeps the cost of the router proportional
    to what is actually assigned rather than to how many targets exist.

    Threading: audio-thread safe. Every field is either an atomic or a pointer into storage the router
    allocates once in prepare() and never resizes.
*/
struct ModulatedRead
{
    /** The unmodulated value, in the target's own plain units. Never null on a resolved read. */
    const std::atomic<float>* base = nullptr;

    /** This target's resolved row, maxVoices + 1 wide. Meaningful only while `assignments` is above zero. */
    const float* resolved = nullptr;

    /** How many live assignments drive this target. Zero means read `base`. */
    const std::atomic<int>* assignments = nullptr;

    /**
        The value `voice` should use this chunk, in the target's plain units.

        @param voice a voice index in 0..maxVoices-1, or ModulationRouter::voicelessIndex for a
                     consumer that has no voice -- which reads the last-triggered voice's value.
    */
    [[nodiscard]] float valueFor(int voice) const noexcept;
};
```

- [x] Implement `valueFor` inline as the compare plus the two loads.
- [x] Create `src/Modulation/ModulationSource.h/.cpp`:

```cpp
/**
    What a modulator implements so the router can drive it, and nothing more.

    Deliberately narrow, for the same reason AhdsrEnvelope knows nothing about parameters: a source
    that could reach the registry would be a source that could not be unit-tested without one.

    **Per-voice is the universal default, and a shared source is the exception that says so.** A
    source returning false from isPerVoice() is asked for one value and every voice reads it.

    Threading: prepare() is message thread; every other call is audio thread and must allocate
    nothing.
*/
class ModulationSource
{
public:
    virtual ~ModulationSource();

    /** Stores the sample rate and returns to a defined start state. Must run before anything else. */
    virtual void prepare(double sampleRate) = 0;

    /** Returns to the state prepare() leaves, so a render starts identically every time. */
    virtual void reset() = 0;

    /** `voice` was triggered. A shared source may ignore it; a per-voice one restarts that voice. */
    virtual void noteOn(int voice) = 0;

    /** `voice` was released. */
    virtual void noteOff(int voice) = 0;

    /**
        Advances by `samples` and leaves every value this source now reads at.

        @param samples the chunk length, always between 1 and Constants::modulationChunkSamples.
        @param context the block's tempo and transport, for a source whose rate or phase follows them.
    */
    virtual void advance(int samples, const ModulationContext& context) = 0;

    /** This source's current output for `voice`, in 0..1. A shared source ignores `voice`. */
    [[nodiscard]] virtual float valueFor(int voice) const noexcept = 0;

    /** Whether each voice reads its own value. False means one shared value for every voice. */
    [[nodiscard]] virtual bool isPerVoice() const noexcept = 0;
};
```

- [x] Declare the context in the same header:

```cpp
/**
    What the host is doing this block, passed to every source rather than reached for.

    A struct passed by const reference for the same reason AhdsrEnvelope::Settings is: one is built
    per block and handed to every source, instead of each source caching its own copy of the same
    four numbers.
*/
struct ModulationContext
{
    double bpm = 120.0;
    double ppqPosition = 0.0;
    bool isPlaying = false;

    /** Samples rendered since the render started, which is what makes a free-running phase reproducible. */
    juce::int64 samplesElapsed = 0;
};
```

- [x] Commit.

---

## Chapter 4 — `ModulationRouter`

The one thing that reads assignments, drives sources and resolves values.

- [x] Create `src/Modulation/ModulationRouter.h/.cpp` with the public surface:

```cpp
class ModulationRouter
{
public:
    /** The voice index a consumer with no voice of its own passes to ModulatedRead::valueFor(). */
    static constexpr int voicelessIndex = Constants::maxVoices;

    /**
        Resolves every declared ModTarget to its read location.

        Throws if a declared target names a parameter or entry that does not exist, which is what
        turns deleting a parameter out from under a target into a startup failure rather than a
        modulation that silently does nothing.
    */
    ModulationRouter(ParameterRegistry& registry, DomainStateRegistry& domainState);

    /** Allocates the offset and resolved tables and clears every source. Message thread. */
    void prepare(double sampleRate);

    /** Registers a source under its frozen id. Message thread, at construction. */
    void addSource(ModulationSourceId id, ModulationSource& source);

    //== audio thread ==========================================================

    /** Caches the block's transport and picks up any assignment change. Once per processBlock. */
    void beginBlock(const ModulationContext& context);

    /** Advances every source by `samples` and rewrites the resolved rows of every assigned target. */
    void advanceChunk(int samples);

    /** Forwards to every source and records the last-triggered voice the voiceless read collapses to. */
    void noteOn(int voice);

    /** Forwards to every source. */
    void noteOff(int voice);

    /** The cached route for `target`, resolved once and held by the consumer forever. */
    [[nodiscard]] ModulatedRead readFor(ModTarget target) const noexcept;

    //== message thread ========================================================

    /**
        Adds an assignment, or adjusts the existing one from the same source onto the same target.

        Never adds a second entry for a pair that already has one, which is what makes an armed drag
        adjust its own modulator rather than stacking duplicates.

        @returns the assignment's index, or -1 when every slot is taken.
    */
    int assign(ModulationSourceId source, ModTarget target, float depth, bool bipolar);

    /** Removes the assignment at `index`, closing the gap so the live ones stay a prefix. */
    void removeAssignment(int index);

    /** The index of the assignment from `source` onto `target`, or -1. */
    [[nodiscard]] int findAssignment(ModulationSourceId source, ModTarget target) const;

    /** The value the audio thread last resolved for `target`, for the on-control marker. */
    [[nodiscard]] float publishedValue(ModTarget target) const noexcept;
};
```

- [x] Give it the private storage, all fixed-size and allocated once:

```cpp
    // One row per target, maxVoices + 1 wide: the extra column is the voiceless read, written as a
    // copy of the last-triggered voice's value rather than as a separate accumulation.
    static constexpr int rowWidth = Constants::maxVoices + 1;

    std::vector<float> resolved;                          // targetCount * rowWidth, sized in prepare()
    std::vector<std::atomic<int>> assignmentCounts;       // one per target
    std::vector<std::atomic<float>> published;            // one per target, for the UI

    // Two assignment arrays and a flip, so the message thread can rebuild the list without the audio
    // thread ever reading a half-written one. A mutex would be the obvious alternative and is not
    // available: beginBlock() runs on the audio thread.
    struct Assignment
    {
        ModulationSourceId source = ModulationSourceId::None;
        ModTarget target = ModTarget::None;
        float depth = 0.0f;
        bool bipolar = false;
        bool enabled = true;
    };

    std::array<std::array<Assignment, Constants::maxModulationAssignments>, 2> assignmentBuffers {};
    std::array<int, 2> assignmentCountsPerBuffer {};
    std::atomic<int> liveBuffer { 0 };
```

- [x] Resolve every target once in the constructor into a `TargetBinding { const std::atomic<float>* base; DomainStateRegistry::Handle entry; int lane; juce::NormalisableRange<float> range; bool isDomainState; }`.
- [x] Write the resolve step for the two tiers: an APVTS target takes `registry.getAudioProcessorValueTreeState().getRawParameterValue(id)` and that parameter's own range; a domain-state target takes the handle and builds a range from `getRange(handle)`.
- [x] Implement `advanceChunk()` as: advance every source once, then walk the live assignment array, accumulating each assignment's contribution into its target's row in **normalised** space.
- [x] Convert the contribution exactly once, per assignment, so unipolar and bipolar share one line:

```cpp
    const float shaped = assignment.bipolar ? (sourceValue * 2.0f - 1.0f) : sourceValue;
    accumulator[voice] += assignment.depth * shaped;
```

- [x] After accumulating, resolve each touched target's row: clamp the normalised sum into 0..1, then map back through the binding's range, and quantise it for a `Bool`, `Int` or `Enum` domain-state target by snapping to the nearest whole step.
- [x] Copy the last-triggered voice's column into `rowWidth - 1` so a voiceless consumer reads it.
- [x] Store each target's resolved voiceless value into `published` so the UI can read it.
- [x] Zero only the rows that were touched last chunk, tracked in a small fixed-size touched-target list, so the cost stays proportional to what is assigned.
- [x] Rebuild the assignment array in `beginBlock()` only when the entry's version counter has moved, reading it into the spare buffer and flipping — the read is a fixed walk over the entry, allocation-free, so it is legal on the audio thread.
- [x] Commit.

---

## Chapter 5 — Tests

The substrate is unit-tested before anything depends on it, which is the whole reason it lands alone.

- [x] Write `ModulationRouterTests.cpp` covering:
  - [x] An unmodulated target reads exactly its base value, for every declared target.
  - [x] A unipolar assignment at depth `d` with a source at 0 reads base, and at 1 reads base plus `d` of the range.
  - [x] A bipolar assignment at source 0.5 reads base.
  - [x] Two assignments on one target sum and clamp once, never twice.
  - [x] A `Bool` target quantises at 0.5 and never returns an intermediate value.
  - [x] `assign()` twice with the same source and target adjusts rather than adding a second entry.
  - [x] `assign()` returns −1 once `maxModulationAssignments` are live.
  - [x] `removeAssignment()` keeps the live assignments a contiguous prefix.
  - [x] A voiceless read returns the last-triggered voice's value, and the global row when no voice is active.
  - [x] The same chunk sequence produces identical values at chunk sizes 1, 32 and 512.
- [x] Add an allocation assertion over `beginBlock`, `advanceChunk`, `noteOn` and `noteOff`, in the shape `OvertoneEngineAllocationTests` already uses.
- [x] Run `python scripts/run_unit_tests.py`.
- [x] Commit.

---

## Chapter 6 — Documentation

- [x] Write `docs/human-documentation/src/Modulation/ModulationTargets.md`, recording why the numbering is authored rather than derived, and that harmonic arrays are permanently excluded because per-partial targets would exhaust the assignment cap.
- [x] Write `docs/human-documentation/src/Modulation/ModulationRouter.md`, recording the chunk grid's block-size independence, the two-buffer assignment flip, and the last-triggered-voice collapse with its stated cost on a chord.
- [x] Write `docs/human-documentation/src/Modulation/ModulatedRead.md` and `.../ModulationSource.md`.
- [x] Update `docs/structure.md` with the five new `src/Modulation/` files.
- [x] Append to `docs/conventions.md`: modulation resolves at read and is never written back into a parameter or a domain-state entry, and a discrete target is quantised on read so a boolean is a two-entry enum whose boundary sits at 0.5.
- [x] Add `docs/glossary.md` entries for **modulation chunk**, **modulation target**, **assignment** and **voiceless read**.
- [x] Run `python scripts/check_doc_links.py` and `python scripts/check_comments.py`.
- [x] Commit.
