# gm-1: Generator identity

Gives generators 2 to 8 their parameters, entries, targets and scopes, and adds the roster, with no audible change.

Design: `docs/plugin-vision.md` §4.2 "Demo slice"; stereo: `docs/overviews/2026-10-31_stereo-mono-research.md`.

Set order: gm-1 identity, gm-2 voice pool, gm-3 bank, gm-4 list UI, gm-5 signal path, gm-6 cable strip, gm-7 matrix UI, gm-8 strips, gm-9 AM/RM, gm-10 unison, gm-11 FM/PM, gm-12 feedback and close-out.

## Status

- **Finished** 2026-10-31, committed as `ba1f1a0`.
- Last completed: chapter 3.
- Next: nothing in this plan.
- Drift: `largestTargetNumber` is 26311, not 26567, and `ModulationTargetsTests` took the new expectation.
- Null tests: every baselined case passes except the aliasing case, which needs the hand-flipped `frequencyOffsetAliasingEnabled`; cases with no approved baseline report NEW.
- Benchmark `--compare`: #0 0.31% (-9.1%), #1 1.24% (-6.7%), #2 5.89% (+1.8%), #3 0.38% (-3.9%), #4 6.05% (+2.3%).

## Files to be touched

| File | Change |
|---|---|
| `src/Core/Util/Constants.h` | `generatorSlotCount`. |
| `src/Core/Parameters/ParameterScope.h` | `Oscillator2`..`Oscillator8`, `oscillatorScope()`. |
| `src/Core/Parameters/ParameterConfigs.h` | `generatorID()`, `generatorDisplayName()`. |
| `src/Core/Parameters/ParameterRegistry.cpp` | The generator group in a loop. |
| `src/Core/Parameters/DomainStateConfigs.h` | Per-generator entries in a loop, `generatorRosterID`, `oscAmpEnvID`. |
| `src/Modulation/ModulationTargets.h` | The generator target family. |
| `src/Modulation/ModulationRouter.cpp` | Bindings for every generator. |
| `src/Modulation/Matrix/ModTargetPath.cpp` | Paths for every generator. |
| `src/Generate/GeneratorRoster.h/.cpp` | New: which generators the patch holds. |
| `src/PluginProcessor.h/.cpp` | Owns the roster. |
| `src/Tests/UnitTests/ParameterRegistryTests.cpp`, `DomainStateRegistryTests.cpp`, `InitPresetTests.cpp` | New expectations. |
| `src/Tests/UnitTests/GeneratorBankTests.cpp` | New: roster tests; approved as a new suite by the developer. |
| `docs/structure.md`, `docs/glossary.md`, `docs/lessons.md`, `docs/human-documentation/` | Sync. |

## Chapter 1: Ids and scopes

Every generator needs names of its own, and generator 1 keeps its frozen ones.

```cpp
// Constants.h
/** How many generators a patch can hold, which is also the matrix's slot count. */
static constexpr int generatorSlotCount = 8;

// ParameterScope.h, after Oscillator1 and in order
Oscillator2, Oscillator3, Oscillator4, Oscillator5, Oscillator6, Oscillator7, Oscillator8,

/** The scope of generator `generator`, 0-based. */
[[nodiscard]] inline ParameterScope oscillatorScope(const int generator) noexcept
{
    constexpr std::array<ParameterScope, 8> scopes { ParameterScope::Oscillator1, ParameterScope::Oscillator2,
                                                     ParameterScope::Oscillator3, ParameterScope::Oscillator4,
                                                     ParameterScope::Oscillator5, ParameterScope::Oscillator6,
                                                     ParameterScope::Oscillator7, ParameterScope::Oscillator8 };
    return scopes[(size_t) generator];
}

// ParameterConfigs.h
/** `id` for generator `generator`, 0-based: generator 0 keeps `id`; above it an osc1_ prefix is renumbered and any other id gains oscN_. */
[[nodiscard]] static juce::String generatorID(int generator, const juce::String& id);

/** `name` for generator `generator`: unchanged for generator 0, "Osc N " + name above it. */
[[nodiscard]] static juce::String generatorDisplayName(int generator, const juce::String& name);
```

- [x] Write tests first in `ParameterRegistryTests`: `octave` for 0, `osc3_octave` for 2, `osc3_ins1_p1` from `osc1_ins1_p1`, and every generator's ids unique.
- [x] Add `generatorSlotCount`, the scopes and both functions.
- [x] Change `ParameterConfigs::insertDepthVolumeID`, `insertDepthPhaseID`, `insertDepthRatioID` and `insertParamID` to keep their signature, and add overloads taking `(int generator, int block ...)` that pass through `generatorID()`.
- [x] In `ParameterRegistry.cpp`, wrap the thirteen `ParameterScope::Oscillator1` pushes at lines 259-280 and 416-481 in `for generator in 0..generatorSlotCount`, using `oscillatorScope()`, `generatorID()` and `generatorDisplayName()`.
- [x] In `DomainStateConfigs::declarations`, loop the same way over `harmonicVolumeID`, `harmonicPhaseID`, `harmonicRatioID`, `oscMuteID`, `oscPolarityID`, `oscHardClipID`, `oscSoftClipID`, the four `chain*ID` entries and `insertCurveID()`, moving their scope to `oscillatorScope(generator)`.
- [x] Add `DomainStateConfigs::generatorEntryID(int generator, const juce::String& id)` forwarding to `ParameterConfigs::generatorID()`.
- [x] Add `oscAmpEnvID = "osc_amp_env"`, a Bool defaulting true, per generator in the same loop.
- [x] Add `generatorRosterID = "generator_roster"`, a Bool[`generatorSlotCount`] in `ParameterScope::Global`, true for element 0 only.
- [x] Run the unit tests and confirm `InitPresetTests` still covers every scope.

## Chapter 2: Targets

Modulation must reach every generator, and saved numbers stay frozen.

```cpp
// ModulationTargets.h, public, after the effect family
/** Where generators 2 to 8 start: above every effect number, and below the mixer family. */
static constexpr int generatorTargetBase = 24576;

/** The stride between generators; generator 1's numbers end below it. */
static constexpr int generatorTargetStride = 256;

/** `target`, which is generator 1's, for `generator`, 0-based; generator 0 returns it unchanged. */
[[nodiscard]] static constexpr ModTarget generatorTarget(const int generator, const ModTarget target) noexcept
{
    return generator == 0 ? target
                          : (ModTarget) (generatorTargetBase + (generator - 1) * generatorTargetStride + (int) target);
}

/** The 0-based generator owning `target`, or -1 for a value no generator owns. */
[[nodiscard]] static constexpr int generatorOf(ModTarget target) noexcept;

/** Generator 1's number for `target`, which any generator may own. */
[[nodiscard]] static constexpr ModTarget firstGeneratorTargetOf(ModTarget target) noexcept;
```

- [x] Write tests first in `ModulationRouterTests`: `generatorTarget(3, Osc1_OutputVolume)` resolves generator 4's parameter, and `generatorOf()` inverts it across the insert family.
- [x] Add the family and include it in `largestTargetNumber`, whose existing `static_assert` against `extendedDepthOffset` it passes at 26311.
- [x] Add a `static_assert` that `largestEffectTargetNumber < generatorTargetBase`.
- [x] In `ModulationRouter.cpp` lines 46-60 and 93-112, loop the bindings over every generator through `generatorTarget()`, `generatorID()` and `generatorEntryID()`.
- [x] In `ModTargetPath::of()`, route any `generatorOf() >= 0` number to `firstGeneratorTargetOf()` first and name the folder "Overtone Generator N".
- [x] Delete `ModTargetPath`'s `generatorName` constant and grep comments naming it.

## Chapter 3: Roster

One class owns which generators exist, as `ModulatorRoster` does for modulators.

```cpp
// src/Generate/GeneratorRoster.h
/** Which generators the patch holds: the one writer of generator_roster. Message thread, except `isHeldAudio()`. */
class GeneratorRoster
{
public:
    enum class Type { Overtone };

    /** All three references must outlive this. */
    GeneratorRoster(ModulationRouter& router, ParameterRegistry& registry, DomainStateRegistry& domainState);

    /** The 0-based generators held, ascending. */
    [[nodiscard]] std::vector<int> getHeld() const;

    /** Whether `generator` is held. */
    [[nodiscard]] bool contains(int generator) const;

    /** Whether `generator` is held, safe on the audio thread. */
    [[nodiscard]] bool isHeldAudio(int generator) const noexcept;

    /** Whether another generator fits. */
    [[nodiscard]] bool canAdd() const;

    /** Whether `generator` may go: it is held and is not the last. */
    [[nodiscard]] bool canRemove(int generator) const;

    /** Adds `type` at the lowest free slot with default settings; -1 at the cap. */
    int add(Type type);

    /** Resets `generator`, drops every assignment onto its values, and clears its hold; refused when `canRemove()` is false. */
    void remove(int generator);

    /** How many assignments remove() would take with it. */
    [[nodiscard]] int assignmentCount(int generator) const;

    /** The roster entry, for a surface watching it. */
    [[nodiscard]] DomainStateRegistry::Handle getHandle() const noexcept { return rosterEntry; }

private:
    /** Returns every parameter and entry of `generator`'s scope to its default. */
    void resetGenerator(int generator);

    ModulationRouter& router;
    ParameterRegistry& registry;
    DomainStateRegistry& domainState;
    DomainStateRegistry::Handle rosterEntry;
};
```

- [x] Write `GeneratorBankTests` first, category `"Core"`, rule 1 state transitions: lowest free slot, last refused, removal clears assignments, a reused slot comes back at defaults.
- [x] Run `python scripts/new_file.py` for the pair, implement it, and add `GeneratorRoster generatorRoster` and `getGeneratorRoster()` to the processor after `modulatorRoster`.
- [x] Update `docs/structure.md`, add *generator roster* to `docs/glossary.md`, and append the human docs without reading them.
- [x] Run unit tests, null tests and `python scripts/check_comments.py`; the null tests must not change.
- [x] Commit `feat(generate): identity for eight generators`.
- [x] Run the benchmark with `--compare` and record it here, since the router's binding table grew.
