# Effects 2 — Patch model

Builds the patcher's authoritative domain model: which effect instances exist, where they sit, how they are cabled, and the rules that keep every instance on its own parameter set.

## Status

- **Finished 2026-10-17.**
- Order: fx-1-daw-limit-research → **fx-2-patch-model** → fx-3-parameters → fx-4-engine → fx-5-canvas → fx-6-canvas-keyboard → fx-7-filter → fx-8-eq → fx-9-compressor → fx-10-distortion → fx-11-chorus → fx-12-delay → fx-13-reverb → fx-14-reverb-special-modes.
- Last completed: chapter 4.
- Next: none; fx-3-parameters is the active plan.
- Drift: implemented as declared, plus `EffectConfigs` position/view lane constants and two private `EffectsPatch` helpers (`isValidSlot`, `restoreDefault`); trailing member comments became `/** */` blocks per the comment convention.

## Settled decisions

- The patch is stored as domain-state entries rather than a bespoke `<EffectsPatch>` tree, because domain state is the codebase's one serialized, single-write-path home for non-automatable state.
- Every instance lives in a fixed **slot**: each type owns a contiguous run of slots, one per parameter set, so slot = type's first slot + set index.
- A new instance takes the lowest free set of its type, and nothing ever shifts to fill a gap (2026-10-16 grilling).
- Audio In and Audio Out always exist, cannot be added or removed, and the output-bus constant is 1 in the demo.
- A new patch holds one Audio In → Audio Out cable.
- Cable rows are not identities: a cable's gains, mute and solo belong to the **cable slot** at each node end, so closing a gap in the cable list moves nothing a host or modulator points at.
- Every node has 8 cable slots, and a connection takes the lowest free slot at each end.
- While a cable is soloed, every other cable sharing its source node or its destination node is silenced; at most one cable is soloed patch-wide.
- Deleting an instance resets everything it owned (its parameters, cable gains, mute/solo, mode, option, bypass, EQ bands), as the harmonic inserts already do.
- The unit-test cap rises from 54 to 55 for `EffectsPatchTests` (developer approval 2026-10-16; category: state-machine transitions and a serialization round-trip).

## Files to be touched

| File | Change |
|---|---|
| `src/Core/Util/Constants.h` | `outputBusCount`, `effectInstanceCap`, `effectCablesPerNode`. |
| `src/Core/Parameters/ParameterScope.h` | `Effects` enumerator. |
| `src/Core/Parameters/EffectConfigs.h` | New: effect types, slot table, mode enums, the patch's domain-state entries. |
| `src/Core/Parameters/DomainStateConfigs.h` | Appends the effects entries. |
| `src/Effects/Patch/EffectsPatch.h` / `.cpp` | New: the patch's message-thread API. |
| `src/PluginProcessor.h` / `.cpp` | Owns one `EffectsPatch`; `getEffectsPatch()`. |
| `src/Tests/UnitTests/EffectsPatchTests.cpp` | New. |
| `docs/conventions.md`, `docs/structure.md`, `docs/glossary.md` | See chapter 4. |
| `docs/human-documentation/src/Core/Parameters/EffectConfigs.md`, `docs/human-documentation/src/Effects/Patch/EffectsPatch.md` | New. |

---

## Chapter 1 — Types, slots and entries

This chapter declares every effect type and the domain-state entries the patch is stored in.

Not testable on its own: declarations; chapter 2's test covers them through `EffectsPatch`.

### `Constants.h` additions (beside `maxModulationAssignments`)

```cpp
/** How many output buses the Output Mixer feeds the patcher; 1 until the mixer exists, and every Audio In count reads it. */
static constexpr int outputBusCount = 1;

/** How many instances of one effect type a patch may hold, which is also how many parameter sets that type pre-allocates. */
static constexpr int effectInstanceCap = 8;

/** How many cables one node may carry, which bounds the per-cable parameters a node pre-allocates. */
static constexpr int effectCablesPerNode = 8;
```

### `ParameterScope.h`

Append after `Modulation`:

```cpp
/** The Effects tab: every effect instance, its cables, and the canvas view. */
Effects
```

### Declaration — `src/Core/Parameters/EffectConfigs.h`

Header-only; includes `<JuceHeader.h>`, `"Core/Util/Constants.h"`, `<array>`, `<functional>` and `<vector>`. It returns its entries as plain `EntrySpec` data that `DomainStateConfigs` converts, so `DomainStateConfigs.h` includes `EffectConfigs.h` and never the reverse.

```cpp
/** Every effect type, numbered once and frozen: a saved patch stores these numbers. */
enum class EffectType : int
{
    None       = 0,
    AudioIn    = 1,
    AudioOut   = 2,
    Reverb     = 3,
    Delay      = 4,
    Distortion = 5,
    Eq         = 6,
    Compressor = 7,
    Chorus     = 8,
    Filter     = 9
};

/** Frozen mode numbers per type; a saved patch stores them. */
enum class ReverbMode     : int { Room, Chamber, Hall, Plate, Cathedral, Ambient, Shimmer, Gated, Reverse };
enum class DelayMode      : int { Stereo, Wide, PingPong, Dual, MidSide, Diffuse };
enum class DelayTimeMode  : int { Milliseconds, Synced, Samples, Frequency };
enum class DistortionMode : int { Tube, Tape, Diode, Overdrive, Distortion, Fuzz, SoftClip, HardClip, Asymmetric, Rectify, Wavefold, SineFold };
enum class CompressorMode : int { Clean, Glue, Fet, Opto };
enum class DetectorSource : int { Internal, Sidechain, Both };
enum class ChorusMode     : int { Classic, Ensemble, Dimension, Multi };
enum class FilterType     : int { LowPass, HighPass, BandPass, Notch, Peak };
enum class FilterSlope    : int { Slope12, Slope24 };
enum class EqBandType     : int { Bell, LowShelf, HighShelf, LowCut, HighCut, Notch, BandPass, TiltShelf };
enum class EqSlope        : int { Slope6, Slope12, Slope24, Slope36, Slope48 };
enum class EqPlacement    : int { Stereo, Left, Right, Mid, Side };

/** One effect type's fixed facts. */
struct EffectTypeInfo
{
    EffectType type;
    const char* idPrefix;       // parameter-ID prefix, e.g. "reverb" -> "reverb3_decay"
    const char* displayName;    // "Reverb"
    int instanceCap;            // how many parameter sets the type pre-allocates
    int inputNodes;             // 0 for Audio In
    int outputNodes;            // 0 for Audio Out
    bool userAddable;           // false for Audio In / Audio Out
    int defaultMode;            // fx_mode default for this type
    int defaultOption;          // fx_option default for this type
};

class EffectConfigs
{
public:
    EffectConfigs() = delete;

    static constexpr int maxInputNodes  = 2;   // the compressor's main + sidechain
    static constexpr int maxOutputNodes = 1;
    static constexpr int cablesPerNode  = Constants::effectCablesPerNode;
    static constexpr int eqBandCount    = 8;
    static constexpr int eqBandLaneCount = 4;  // type, slope, placement, enabled
    static constexpr int eqBandTypeLane = 0, eqBandSlopeLane = 1, eqBandPlacementLane = 2, eqBandEnabledLane = 3;

    /** The type table, in slot order; Audio In and Audio Out first. */
    static constexpr std::array<EffectTypeInfo, 9> types {{
        { EffectType::AudioIn,    "audioIn",  "Audio In",   Constants::outputBusCount, 0, 1, false, 0, 0 },
        { EffectType::AudioOut,   "audioOut", "Audio Out",  1,                         1, 0, false, 0, 0 },
        { EffectType::Reverb,     "reverb",   "Reverb",     Constants::effectInstanceCap, 1, 1, true, (int) ReverbMode::Hall, 0 },
        { EffectType::Delay,      "delay",    "Delay",      Constants::effectInstanceCap, 1, 1, true, (int) DelayMode::Stereo, (int) DelayTimeMode::Milliseconds },
        { EffectType::Distortion, "dist",     "Distortion", Constants::effectInstanceCap, 1, 1, true, (int) DistortionMode::Tube, 0 },
        { EffectType::Eq,         "eq",       "EQ",         Constants::effectInstanceCap, 1, 1, true, 0, 0 },
        { EffectType::Compressor, "comp",     "Compressor", Constants::effectInstanceCap, 2, 1, true, (int) CompressorMode::Clean, (int) DetectorSource::Internal },
        { EffectType::Chorus,     "chorus",   "Chorus",     Constants::effectInstanceCap, 1, 1, true, (int) ChorusMode::Classic, 4 },
        { EffectType::Filter,     "filter",   "Filter",     Constants::effectInstanceCap, 1, 1, true, (int) FilterType::LowPass, (int) FilterSlope::Slope12 },
    }};

    /** The info row for `type`; Audio In's row for None or an unknown value, which no caller passes on purpose. */
    [[nodiscard]] static constexpr const EffectTypeInfo& info(EffectType type) noexcept;

    /** The first slot `type` owns. */
    [[nodiscard]] static constexpr int firstSlot(EffectType type) noexcept;

    /** The sum of every type's instanceCap. */
    [[nodiscard]] static constexpr int computeSlotCount() noexcept;

    /** How many slots exist across every type: 58 in the demo. */
    static constexpr int slotCount = computeSlotCount();

    /** The type owning `slot`, or None out of range. */
    [[nodiscard]] static constexpr EffectType typeOfSlot(int slot) noexcept;

    /** `slot`'s 0-based set index within its type, or -1 out of range. */
    [[nodiscard]] static constexpr int setOfSlot(int slot) noexcept;

    /** The slot of `type`'s set `set` (0-based), or -1 out of range. */
    [[nodiscard]] static constexpr int slotOf(EffectType type, int set) noexcept;

    /** The slot Audio In for bus `bus` (0-based) occupies. */
    [[nodiscard]] static constexpr int audioInSlot(int bus) noexcept { return slotOf(EffectType::AudioIn, bus); }

    /** The slot Audio Out occupies. */
    [[nodiscard]] static constexpr int audioOutSlot() noexcept { return slotOf(EffectType::AudioOut, 0); }

    /** "Reverb 2", or "Audio In" / "Audio Out" for those types (bus number appended only when outputBusCount > 1). */
    [[nodiscard]] static juce::String instanceName(int slot);

    /** `slot`'s parameter-ID stem, 1-based: "reverb2", "audioIn1", "audioOut1". */
    [[nodiscard]] static juce::String instanceStem(int slot);

    /** How many cable rows the cable entry holds: every output-node cable slot in the patch. */
    static constexpr int maxCables = slotCount * maxOutputNodes * cablesPerNode;

    /** Index of one output cable slot in the mute and solo entries. */
    [[nodiscard]] static constexpr int outputCableIndex(int slot, int node, int cable) noexcept
    {
        return (slot * maxOutputNodes + node) * cablesPerNode + cable;
    }

    // Domain-state entry IDs, all ParameterScope::Effects.
    static inline const juce::String occupiedID  { "fx_occupied" };   // Bool [slotCount]
    static inline const juce::String positionID  { "fx_position" };   // Float [slotCount] x stride 2 (x, y), canvas units
    static inline const juce::String bypassID    { "fx_bypass" };     // Bool [slotCount]
    static inline const juce::String modeID      { "fx_mode" };       // Int [slotCount], meaning per type
    static inline const juce::String optionID    { "fx_option" };     // Int [slotCount], meaning per type
    static inline const juce::String cablesID    { "fx_cables" };     // Float [maxCables] x stride 6, a live prefix
    static inline const juce::String cableMuteID { "fx_cable_mute" }; // Bool [slotCount * maxOutputNodes * cablesPerNode]
    static inline const juce::String cableSoloID { "fx_cable_solo" }; // Bool, same shape
    static inline const juce::String eqBandID    { "fx_eq_band" };    // Int [eqCap * eqBandCount] x stride 4
    static inline const juce::String viewID      { "fx_view" };       // Float [1] x stride 3 (panX, panY, zoom)

    static constexpr int cableLaneCount = 6;
    static constexpr int cableSourceSlotLane = 0, cableSourceNodeLane = 1, cableSourceCableLane = 2;
    static constexpr int cableDestSlotLane = 3, cableDestNodeLane = 4, cableDestCableLane = 5;

    static constexpr float positionLimit = 100000.0f;
    static constexpr float minZoom = 0.25f, maxZoom = 2.0f;

    /** Audio In's and Audio Out's default canvas positions. */
    static constexpr float audioInDefaultX = -240.0f, audioOutDefaultX = 240.0f;

    /** One entry declaration as plain data, converted by DomainStateConfigs. */
    struct EntrySpec
    {
        juce::String id;
        int kind;                 // DomainStateConfigs::Kind as int: 0 Bool, 1 Int, 2 Float, 3 Enum
        int elementCount;
        int stride;
        float rangeMin;
        float rangeMax;
        std::function<float(int element, int lane)> defaultGenerator;
        int defaultActiveCount;   // -1 for all
    };

    /** The ten effects entries, in allocation order. */
    [[nodiscard]] static std::vector<EntrySpec> entrySpecs();

    /** The default of one EQ band lane: band 0 Low Cut, band 7 High Cut, the rest Bell; slope 12 dB; Stereo; disabled. */
    [[nodiscard]] static float eqBandDefault(int band, int lane) noexcept;
};
```

Implementation notes, one per function:
- `info` walks `types` linearly; `firstSlot` sums `instanceCap` of earlier rows; `computeSlotCount` is the same sum over all rows.
- A static data member cannot call a member function of its own still-incomplete class, so `types` and the body of `computeSlotCount` live in a `namespace EffectConfigsDetail` above the class, and the members forward to them.
- `typeOfSlot`/`setOfSlot` walk the rows subtracting caps; out of range answers `None` / -1.
- `entrySpecs()` declares, in order: occupied (default 1 for the Audio In and Audio Out slots, else 0), position (Audio In `(audioInDefaultX, 0)`, Audio Out `(audioOutDefaultX, 0)`, else 0; range ±`positionLimit`), bypass (0), mode (range 0..63, default the slot type's `defaultMode`), option (range 0..63, default the slot type's `defaultOption`), cables (range 0..`slotCount`, element 0 = `{audioInSlot(0), 0, 0, audioOutSlot(), 0, 0}`, else 0, default active count 1), cable mute (0), cable solo (0), EQ bands (`eqBandDefault`, range 0..63, element = set * eqBandCount + band), view (lanes 0 and 1 default 0, lane 2 default 1; range ±`positionLimit`).

### `DomainStateConfigs.h`

- Include `"Core/Parameters/EffectConfigs.h"`.
- At the end of `createEntryDeclarations()`, before `return`, append each `EffectConfigs::entrySpecs()` row as `{ ParameterScope::Effects, spec.id, (Kind) spec.kind, spec.elementCount, spec.stride, spec.rangeMin, spec.rangeMax, spec.defaultGenerator, spec.defaultActiveCount }`.
- `layoutVersion` stays 1: adding entries changes no existing entry's meaning.

### Checkboxes

- [x] Add the three constants and the `Effects` scope as declared.
- [x] Write `EffectConfigs.h` as declared, with the project file-header block, and `static_assert(slotCount == 58)` plus `static_assert(maxCables == 464)` so a cap change is a deliberate edit.
- [x] Append the entries in `DomainStateConfigs::createEntryDeclarations()`.
- [x] Update `DomainStateRegistryTests`' expected declaration count (line 89) by the ten new entries if it states a literal.
- [x] Add `ParameterScope::Effects` to the `allScopes` arrays in `DomainStateRegistryTests.cpp`, `InitPresetTests.cpp` and `ParameterRegistryTests.cpp`, so the exhaustiveness tests cover the new entries.

---

## Chapter 2 — `EffectsPatch` and its test

This chapter writes the test first, then the class every patch edit goes through.

Testable under rule 1 (state-machine transitions; serialization round-trip).

### Declaration — `src/Effects/Patch/EffectsPatch.h`

```cpp
#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/EffectConfigs.h"
#include "Core/Parameters/ParameterRegistry.h"

#include <vector>

/**
    The effects patch: which instances exist, where they sit, how they are cabled, and their set-and-forget choices.

    Message thread only; every mutator writes domain state or calls setValueNotifyingHost().
    Holds both registries by reference; they must outlive it.
    Out-of-range slots, nodes and cable indices are ignored by mutators and answer benign values from getters.
*/
class EffectsPatch
{
public:
    EffectsPatch(DomainStateRegistry& domainState, ParameterRegistry& parameters);

    /** One node: a slot and a 0-based node index among that slot's inputs or its outputs. */
    struct NodeRef
    {
        int slot = -1;
        int node = 0;
        bool operator==(const NodeRef&) const = default;
    };

    /** One live cable, read out of the entry. */
    struct Cable
    {
        NodeRef source;      // an output node
        int sourceCable = 0; // the source node's cable slot, 0..cablesPerNode-1
        NodeRef destination; // an input node
        int destinationCable = 0;
        bool operator==(const Cable&) const = default;
    };

    enum class ConnectResult
    {
        Connected,
        InvalidNode,      // a slot is unoccupied, or a node index is out of range for its slot's type
        SameEffect,
        AlreadyConnected,
        WouldCycle,
        SourceFull,
        DestinationFull
    };

    // Instances.
    [[nodiscard]] bool isOccupied(int slot) const;
    [[nodiscard]] std::vector<int> getOccupiedSlots() const;           // ascending
    [[nodiscard]] int getInstanceCount(EffectType type) const;
    [[nodiscard]] bool canAdd(EffectType type) const;                   // userAddable and below the cap

    /** Occupies the lowest free set of `type` at `position`; returns its slot, or -1 when `type` cannot be added. */
    int add(EffectType type, juce::Point<float> position);

    /** Empties `slot` and resets everything it owned; Audio In and Audio Out are ignored. */
    void remove(int slot);

    /** remove() for each slot, cables first so no cable is reset twice. */
    void removeAll(const std::vector<int>& slots);

    [[nodiscard]] juce::Point<float> getPosition(int slot) const;
    void setPosition(int slot, juce::Point<float> position);           // clamped to ±positionLimit
    void moveBy(const std::vector<int>& slots, juce::Point<float> delta);

    [[nodiscard]] bool isBypassed(int slot) const;
    void setBypassed(int slot, bool bypassed);

    [[nodiscard]] int getMode(int slot) const;
    void setMode(int slot, int mode);
    [[nodiscard]] int getOption(int slot) const;
    void setOption(int slot, int option);

    /** One EQ band lane of an EQ slot; band 0..eqBandCount-1, lane one of EffectConfigs' eqBand*Lane. */
    [[nodiscard]] int getEqBand(int slot, int band, int lane) const;
    void setEqBand(int slot, int band, int lane, int value);

    // Cables.
    [[nodiscard]] int getCableCount() const;
    [[nodiscard]] Cable getCable(int index) const;                     // default Cable out of range
    [[nodiscard]] ConnectResult canConnect(NodeRef output, NodeRef input) const;

    /** Connects `output` to `input` on the lowest free cable slot at each end; returns why not on failure. */
    ConnectResult connect(NodeRef output, NodeRef input);

    /** Removes cable `index`, closing the gap, and resets both ends' gains and the source end's mute and solo. */
    void disconnect(int index);

    /** Indices of every cable touching `node`, as an output when `isOutput`, else as an input. */
    [[nodiscard]] std::vector<int> getCablesAt(NodeRef node, bool isOutput) const;

    [[nodiscard]] bool isMuted(int cableIndex) const;
    void setMuted(int cableIndex, bool muted);
    [[nodiscard]] bool isSoloed(int cableIndex) const;

    /** Solos cable `cableIndex` and clears every other solo, or clears its own when `soloed` is false. */
    void setSoloed(int cableIndex, bool soloed);

    // The canvas view.
    [[nodiscard]] juce::Point<float> getViewPan() const;
    [[nodiscard]] float getViewZoom() const;
    void setView(juce::Point<float> pan, float zoom);                  // zoom clamped to minZoom..maxZoom

    /** Every parameter ID `slot` owns, for resets; filled by fx-3, empty until then. */
    [[nodiscard]] static juce::StringArray parameterIdsOf(int slot);

    /** The cable-gain parameter ID at one node end, or empty until fx-3. */
    [[nodiscard]] static juce::String cableGainParameterId(NodeRef node, bool isOutput, int cable);

private:
    [[nodiscard]] bool isValidNode(NodeRef node, bool isOutput) const;
    [[nodiscard]] int lowestFreeCable(NodeRef node, bool isOutput) const;   // -1 when all 8 are taken
    [[nodiscard]] bool reaches(int fromSlot, int toSlot) const;             // follows cables source -> destination
    void writeCable(int index, const Cable& cable);
    void resetParameter(const juce::String& id) const;                      // no-op for an unknown or empty ID
    void resetCableEnd(NodeRef node, bool isOutput, int cable);

    DomainStateRegistry& domainState;
    ParameterRegistry& parameters;

    DomainStateRegistry::Handle occupiedHandle, positionHandle, bypassHandle, modeHandle, optionHandle,
                                cablesHandle, muteHandle, soloHandle, eqBandHandle, viewHandle;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EffectsPatch)
};
```

Behaviour rules the implementation follows, one per line:
- `add` scans `type`'s sets from 0 and takes the first unoccupied one; it writes position, mode and option defaults, bypass 0, occupied 1, and for an EQ the eight band defaults.
- `remove` disconnects every cable touching the slot (iterating indices from the end), resets every ID in `parameterIdsOf(slot)`, restores mode/option/bypass/EQ-band defaults through `domainState.getDefault`, sets position to 0 and occupied to 0.
- `canConnect` checks, in order: both nodes valid (`isValidNode`), same slot → `SameEffect`, an existing cable with the same source and destination nodes → `AlreadyConnected`, `reaches(input.slot, output.slot)` → `WouldCycle`, then free cable slots at each end.
- `connect` appends the row at index `getCableCount()` and raises the active count by one.
- `disconnect` shifts rows `index+1..count-1` down by one, lowers the active count, then calls `resetCableEnd` for both ends; `resetCableEnd` resets the gain parameter and, for an output end, sets that cable slot's mute and solo to 0.
- Mute and solo of a cable are read and written at `EffectConfigs::outputCableIndex(source.slot, source.node, sourceCable)`.

### Test — `src/Tests/UnitTests/EffectsPatchTests.cpp`

`class EffectsPatchTests : public juce::UnitTest`, `juce::UnitTest("Effects patch", "Core")`, registered as `static EffectsPatchTests effectsPatchTests;`. Each test builds its own `AddictiveAudioProcessor` and uses `getEffectsPatch()`.

- `beginTest("A fresh patch holds Audio In, Audio Out and one cable between them")`: both occupied, `getCableCount() == 1`, the cable's source is `{audioInSlot(0), 0}` and destination `{audioOutSlot(), 0}`, and `remove()` on either leaves it occupied.
- `beginTest("A new instance takes the lowest free set and nothing shifts")`: add three reverbs (slots `slotOf(Reverb,0..2)`), remove the second, the third is still at set 2, the next add returns set 1's slot.
- `beginTest("The ninth instance of a type is refused")`: eight adds succeed, the ninth returns -1 and `canAdd` is false.
- `beginTest("Connect refuses each invalid case with its own reason")`: one case each for `InvalidNode` (Audio Out as a source; compressor input 2), `SameEffect`, `AlreadyConnected`, `WouldCycle` (A→B then B→A), and `DestinationFull` after eight cables into one input from eight filters.
- `beginTest("Cable slots are lowest-free and freed on disconnect")`: three cables from one output take slots 0, 1, 2; disconnecting the middle frees 1; the next connect takes 1.
- `beginTest("Solo is exclusive")`: soloing cable A then B leaves only B soloed.
- `beginTest("Removing an instance resets what it owned")`: set mode, option and bypass, connect it, remove it; its cables are gone and its mode/option/bypass read their defaults.
- `beginTest("A patch survives a serialization round trip")`: build a patch with three instances, four cables, a mute, a solo and a moved view; `writeInto` a tree, `readFrom` it into a second processor's registry, and every getter on the second patch matches.

### Checkboxes

- [x] Write `EffectsPatchTests.cpp` as specified, including `"PluginProcessor.h"` and `"Effects/Patch/EffectsPatch.h"`.
- [x] In `docs/conventions.md` → Testing rule 5, append "It was raised to 55 on 2026-10-16 for the effects set's `EffectsPatchTests`."
- [x] Write `EffectsPatch.h` as declared and `EffectsPatch.cpp` following the behaviour rules, with `parameterIdsOf` returning `{}` and `cableGainParameterId` returning `{}` for now.
- [x] Add `EffectsPatch effectsPatch;` to `AddictiveAudioProcessor` directly after `domainState`, constructed as `effectsPatch(domainState, registry)`, plus `[[nodiscard]] EffectsPatch& getEffectsPatch() noexcept;` with a one-line contract comment.
- [x] Run `python scripts/run_unit_tests.py --filter "Effects patch"`; every test must pass.
- [x] Commit `feat(effects): patch model with lowest-free instance sets`.

---

## Chapter 3 — Whole-suite check

This chapter proves the new entries break nothing already saved.

Not testable beyond the suites: verified by the existing unit and null tests.

### Checkboxes

- [x] Run `python scripts/run_unit_tests.py`; everything that passed before must pass (the known `UserSettingsManager` standalone-default failure excepted).
- [x] Run the three null-test files (`tests/audio/overtone_tests.json`, `overtone_aliasing_tests.json`, `modulation_tests.json`); every case must report what it did before, since nothing renders through the patch yet.
- [x] Commit any test-count fix from chapter 1 as `test: account for the effects domain-state entries`.

---

## Chapter 4 — Documentation

This chapter records the model where future sessions look for it.

Not testable: documentation.

### Checkboxes

- [x] Append to `docs/conventions.md` → "Parameter, modulation & serialization architecture": "**An effect instance lives in a fixed slot (settled 2026-10-16)** — each type owns a contiguous slot run, one slot per parameter set, so a slot is an identity and never a position."
- [x] Add to `docs/structure.md`: `src/Effects/` as the Effects tab's section folder, `Effects/Patch/EffectsPatch`, `Core/Parameters/EffectConfigs`, and `EffectsPatchTests`, one line each.
- [x] Add to `docs/glossary.md`: "### Slot (effects)" — "One fixed place an effect instance can occupy; each type owns one slot per parameter set, so `reverb3` is always the same slot." and "### Cable slot" — "One of a node's eight places a cable can attach; a cable's gains, mute and solo belong to its cable slots, not to its row in the cable list."
- [x] Write the two human-documentation mirror docs, recording the slot design and the rejected `<EffectsPatch>` tree (domain state already serializes, and a second serialized home would be a second write path).
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; both must report zero findings.
- [x] Mark this plan finished in Status, make fx-3 active (swap its banner for a Status line), and commit `docs: effects patch model conventions, structure and glossary`.
