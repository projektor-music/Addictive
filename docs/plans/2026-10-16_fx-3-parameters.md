# Effects 3 — Parameters and modulation targets

Registers every effect instance's own parameters and every cable gain as host parameters, and makes them, plus bypass, mute and solo, modulation targets.

## Status

- **Finished 2026-10-17.**
- Order: fx-1-daw-limit-research → fx-2-patch-model → **fx-3-parameters** → fx-4-engine → fx-5-canvas → fx-6-canvas-keyboard → fx-7-filter → fx-8-eq → fx-9-compressor → fx-10-distortion → fx-11-chorus → fx-12-delay → fx-13-reverb → fx-14-reverb-special-modes.
- Last completed: chapter 5.
- Next: none; fx-4-engine is the active plan.
- Benchmark (`--compare`, Release, 5800X AVX2+FMA): #0 0.27 %, #1 1.27 %, #2 5.62 %, #3 0.35 %, #4 5.72 % CPU, all within run-to-run noise of the baseline.
- pluginval: passed at strictness 5 in 121 s including the Release build.
- Drift: fx-2 shipped as declared, plus `EffectConfigs::positionLaneCount`, `viewLaneCount` and the `viewPanXLane`/`viewPanYLane`/`viewZoomLane` constants.
- Drift found while implementing: the effect targets made the 128-assignment cap reachable through distinct pairs, so `ModulationRouterTests`' cap case now fills it that way, and the largest-number case now compares against both families.

## Settled decisions

- Each instance owns its type's own named parameters (`reverb3_decay`), never a generic block (2026-10-16 grilling).
- Modes, tonalities, types, slopes, time modes, voice counts and EQ band choices are domain state and neither automatable nor modulatable (2026-10-16 grilling).
- Bypass, cable mute and cable solo are modulatable-only domain state, as §4.3 settles.
- A cable gain is a decibel parameter from −60 dB (silence) to +6 dB, default 0 dB.
- The delay's Time and Time 2 are 0..1 parameters whose meaning follows the instance's time mode, so switching mode keeps one automation lane.
- Effect modulation targets start at 8192, 1,024 numbers per type and 128 per instance, so every family keeps room to grow without a frozen number moving.
- The unit-test cap rises from 55 to 56 for `EffectsDspTests`, created here for the delay-time mapping (developer approval 2026-10-16; category: DSP math with an implementation-independent answer).
- The parameter tables below are the single source every effect plan reads; an effect plan never re-declares a range.

## Files to be touched

| File | Change |
|---|---|
| `src/Core/Parameters/EffectParameterSpecs.h` / `.cpp` | New: every effect's parameter table, face list and IDs. |
| `src/Core/Parameters/DelayTimeMapping.h` / `.cpp` | New: Time's meaning in each time mode. |
| `src/Core/Parameters/ParameterRegistry.h` / `.cpp` | Registers effect parameters and cable gains; `bindModeSources()`. |
| `src/Core/Parameters/DomainStateConfigs.h` | `modAssignmentLaneMax` becomes 32768. |
| `src/Effects/Patch/EffectsPatch.cpp` | `parameterIdsOf()` and `cableGainParameterId()` filled in. |
| `src/Modulation/ModulationTargets.h` | Effect target numbering. |
| `src/Modulation/ModulationRouter.h` / `.cpp` | Binds every effect target; `bindEntryElement()`. |
| `src/PluginProcessor.cpp` | Calls `registry.bindModeSources(domainState)`. |
| `src/Tests/UnitTests/EffectsDspTests.cpp` | New: delay-time mapping. |
| `src/Tests/UnitTests/ModulationTargetsTests.cpp`, `ParameterRegistryTests.cpp` | Extended. |
| `docs/conventions.md`, `docs/structure.md`, `docs/glossary.md`, `docs/human-documentation/src/Core/Parameters/` | See chapter 5. |

---

## Chapter 1 — Parameter tables

This chapter declares every effect parameter once, as data.

Not testable on its own: declarations, covered by chapter 2's registry test.

### Declaration — `src/Core/Parameters/EffectParameterSpecs.h`

```cpp
#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/EffectConfigs.h"
#include "Core/Parameters/ParameterFormats.h"

#include <vector>

/** One effect parameter's declaration; one table per type, in a frozen order that modulation targets index. */
struct EffectParameterSpec
{
    juce::String key;                 // ID suffix: "decay" -> "reverb3_decay"
    juce::String name;                // display suffix: "Decay" -> "Reverb 3 Decay"
    ParameterFormats::Unit unit;
    float min;
    float max;
    float step;
    float skewCentre;                 // EffectParameterSpecs::noSkew for a linear range
    float defaultValue;
    bool isDelayTime = false;         // a 0..1 value shown in the instance's DelayTimeMode
};

class EffectParameterSpecs
{
public:
    EffectParameterSpecs() = delete;

    static constexpr float noSkew = -1.0e9f;

    /** `type`'s table in its frozen order; empty for Audio In, Audio Out and None. */
    [[nodiscard]] static const std::vector<EffectParameterSpec>& specsFor(EffectType type);

    /** Indices into specsFor(type) shown on the compact face, in reading order (left-right, top-bottom). */
    [[nodiscard]] static const std::vector<int>& faceParametersFor(EffectType type);

    /** The index of `key` in specsFor(type), or -1. */
    [[nodiscard]] static int indexOf(EffectType type, const juce::String& key);

    /** "reverb3_decay" for slot reverb set 2 and index of "decay". */
    [[nodiscard]] static juce::String parameterId(int slot, int index);

    /** "Reverb 3 Decay". */
    [[nodiscard]] static juce::String parameterName(int slot, int index);

    /** "reverb3_out1_c4" (output) or "reverb3_in1_c4" (input); node and cable 0-based in, 1-based in the ID. */
    [[nodiscard]] static juce::String cableGainId(int slot, bool isOutput, int node, int cable);

    /** "Reverb 3 Cable 4 Volume", "Compressor 1 Sidechain Cable 2 Gain", "Audio In Cable 1 Volume". */
    [[nodiscard]] static juce::String cableGainName(int slot, bool isOutput, int node, int cable);

    /** "" for a type's only node on that side, else "Main" / "Sidechain" for the compressor's inputs. */
    [[nodiscard]] static juce::String nodeName(EffectType type, bool isOutput, int node);

    // The cable-gain range, shared by every cable end.
    static constexpr float cableGainMinDb = -60.0f, cableGainMaxDb = 6.0f, cableGainStepDb = 0.01f;
    static constexpr float cableGainCentreDb = -12.0f, cableGainDefaultDb = 0.0f;
};
```

`specsFor` builds function-local `static const std::vector` tables on first call (message thread, at registry construction); the EQ's table is built in a loop over its eight bands.

### The tables

Steps: Hz 0.01 (adaptive decimals), ms 0.01 (adaptive), dB 0.01, % 0.1, Normalised 0.01, Semitones 0.01. "—" in the skew column means `noSkew`.

**Reverb** (`reverb`, 20)

| # | key | name | unit | min | max | skew centre | default |
|---|---|---|---|---|---|---|---|
| 0 | mix | Mix | % | 0 | 100 | — | 30 |
| 1 | preDelay | Pre-Delay | ms | 0 | 500 | 50 | 10 |
| 2 | size | Size | % | 0 | 100 | — | 50 |
| 3 | width | Width | % | 0 | 200 | — | 100 |
| 4 | balance | Early/Late | % | 0 | 100 | — | 50 |
| 5 | erSize | ER Size | % | 0 | 100 | — | 50 |
| 6 | erDiffusion | ER Diffusion | % | 0 | 100 | — | 60 |
| 7 | erLowCut | ER Low Cut | Hz | 20 | 2000 | 200 | 20 |
| 8 | erHighCut | ER High Cut | Hz | 1000 | 20000 | 6000 | 20000 |
| 9 | decay | Decay | ms | 100 | 30000 | 2000 | 2000 |
| 10 | diffusion | Diffusion | % | 0 | 100 | — | 70 |
| 11 | damping | Damping | % | 0 | 100 | — | 40 |
| 12 | bassDecay | Bass Decay | % | 25 | 200 | 100 | 100 |
| 13 | modRate | Mod Rate | Hz | 0.05 | 5 | 0.5 | 0.4 |
| 14 | modDepth | Mod Depth | % | 0 | 100 | — | 20 |
| 15 | lowCut | Low Cut | Hz | 20 | 2000 | 200 | 20 |
| 16 | highCut | High Cut | Hz | 1000 | 20000 | 6000 | 12000 |
| 17 | duckAmount | Duck Amount | % | 0 | 100 | — | 0 |
| 18 | duckRelease | Duck Release | ms | 10 | 2000 | 200 | 250 |
| 19 | shimmer | Shimmer Amount | % | 0 | 100 | — | 50 |

Face: Mix, Decay, Size, Pre-Delay (indices 0, 9, 2, 1).

**Delay** (`delay`, 14)

| # | key | name | unit | min | max | skew centre | default |
|---|---|---|---|---|---|---|---|
| 0 | time | Time | delay time | 0 | 1 | — | 0.5 |
| 1 | time2 | Time 2 | delay time | 0 | 1 | — | 0.5 |
| 2 | feedback | Feedback | % | 0 | 100 | — | 35 |
| 3 | feedback2 | Feedback 2 | % | 0 | 100 | — | 35 |
| 4 | lowCut | Low Cut | Hz | 20 | 2000 | 200 | 20 |
| 5 | highCut | High Cut | Hz | 500 | 20000 | 4000 | 12000 |
| 6 | drive | Drive | % | 0 | 100 | — | 0 |
| 7 | modRate | Mod Rate | Hz | 0.05 | 10 | 1 | 0.5 |
| 8 | modDepth | Mod Depth | % | 0 | 100 | — | 0 |
| 9 | mix | Mix | % | 0 | 100 | — | 30 |
| 10 | width | Width | % | 0 | 200 | — | 100 |
| 11 | duckAmount | Duck Amount | % | 0 | 100 | — | 0 |
| 12 | duckRelease | Duck Release | ms | 10 | 2000 | 200 | 250 |
| 13 | diffusion | Diffusion | % | 0 | 100 | — | 50 |

Face: Time, Feedback, Mix, High Cut (0, 2, 9, 5). Time rows use `unit = Normalised`, `step = 0`, `isDelayTime = true`.

**Distortion** (`dist`, 11)

| # | key | name | unit | min | max | skew centre | default |
|---|---|---|---|---|---|---|---|
| 0 | drive | Drive | dB | 0 | 48 | — | 12 |
| 1 | bias | Bias | % | −100 | 100 | — | 0 |
| 2 | character | Character | % | 0 | 100 | — | 50 |
| 3 | preLowCut | Pre Low Cut | Hz | 20 | 2000 | 200 | 20 |
| 4 | preHighCut | Pre High Cut | Hz | 1000 | 20000 | 6000 | 20000 |
| 5 | postLowCut | Post Low Cut | Hz | 20 | 2000 | 200 | 20 |
| 6 | postHighCut | Post High Cut | Hz | 1000 | 20000 | 6000 | 20000 |
| 7 | postTilt | Post Tilt | dB | −12 | 12 | — | 0 |
| 8 | mix | Mix | % | 0 | 100 | — | 100 |
| 9 | output | Output | dB | −24 | 12 | — | 0 |
| 10 | autoGain | Auto Gain | % | 0 | 100 | — | 100 |

Face: Drive, Character, Post High Cut, Mix (0, 2, 6, 8).

**EQ** (`eq`, 26): for band b = 1..8, three rows `b{b}Freq` "Band {b} Freq" (Hz, 20–20000, centre 1000, defaults 60, 150, 350, 800, 1800, 3500, 7000, 12000), `b{b}Gain` "Band {b} Gain" (dB, −24–24, —, 0), `b{b}Q` "Band {b} Q" (Normalised, 0.1–18, centre 1, 0.71); then `output` "Output" (dB, −24–12, —, 0) and `gainScale` "Gain Scale" (%, 0–200, —, 100). Indices: band b's rows are 3(b−1)..3(b−1)+2, output 24, gainScale 25. Face: Output, Gain Scale (24, 25).

**Compressor** (`comp`, 11)

| # | key | name | unit | min | max | skew centre | default |
|---|---|---|---|---|---|---|---|
| 0 | threshold | Threshold | dB | −60 | 0 | — | −18 |
| 1 | ratio | Ratio | Normalised | 1 | 20 | 4 | 4 |
| 2 | upThreshold | Upward Threshold | dB | −80 | 0 | — | −40 |
| 3 | upRatio | Upward Ratio | Normalised | 1 | 20 | 2 | 1 |
| 4 | attack | Attack | ms | 0.1 | 300 | 10 | 10 |
| 5 | release | Release | ms | 5 | 3000 | 150 | 150 |
| 6 | knee | Knee | dB | 0 | 24 | — | 6 |
| 7 | detectorLowCut | Detector Low Cut | Hz | 20 | 500 | 100 | 20 |
| 8 | stereoLink | Stereo Link | % | 0 | 100 | — | 100 |
| 9 | makeup | Makeup | dB | −12 | 24 | — | 0 |
| 10 | mix | Mix | % | 0 | 100 | — | 100 |

Face: Threshold, Ratio, Attack, Release (0, 1, 4, 5).

**Chorus** (`chorus`, 10)

| # | key | name | unit | min | max | skew centre | default |
|---|---|---|---|---|---|---|---|
| 0 | rate | Rate | Hz | 0.02 | 10 | 0.8 | 0.6 |
| 1 | depth | Depth | % | 0 | 100 | — | 50 |
| 2 | drift | Drift | % | 0 | 100 | — | 20 |
| 3 | delay | Delay | ms | 1 | 40 | 10 | 12 |
| 4 | feedback | Feedback | % | 0 | 50 | — | 0 |
| 5 | spread | Spread | % | 0 | 100 | — | 80 |
| 6 | character | Character | % | 0 | 100 | — | 50 |
| 7 | lowCut | Low Cut | Hz | 20 | 2000 | 200 | 150 |
| 8 | highCut | High Cut | Hz | 1000 | 20000 | 6000 | 16000 |
| 9 | mix | Mix | % | 0 | 100 | — | 50 |

Face: Rate, Depth, Spread, Mix (0, 1, 5, 9).

**Filter** (`filter`, 8)

| # | key | name | unit | min | max | skew centre | default |
|---|---|---|---|---|---|---|---|
| 0 | cutoff | Cutoff | Hz | 20 | 20000 | 1000 | 1000 |
| 1 | resonance | Resonance | % | 0 | 100 | — | 10 |
| 2 | drive | Drive | dB | 0 | 24 | — | 0 |
| 3 | keyTrack | Key Track | % | 0 | 100 | — | 0 |
| 4 | spread | Spread | Semitones | −24 | 24 | — | 0 |
| 5 | peakGain | Peak Gain | dB | −24 | 24 | — | 6 |
| 6 | mix | Mix | % | 0 | 100 | — | 100 |
| 7 | output | Output | dB | −24 | 12 | — | 0 |

Face: Cutoff, Resonance, Drive, Mix (0, 1, 2, 6).

### Checkboxes

- [x] Write `EffectParameterSpecs.h` as declared and `EffectParameterSpecs.cpp` holding the seven tables exactly as above, each followed by a `jassert(table.size() == N)` with its count (20, 14, 11, 26, 11, 10, 8), and the delay's Time rows with `step = 0`.
- [x] Name functions: `parameterId` = `EffectConfigs::instanceStem(slot) + "_" + key`; `parameterName` = `EffectConfigs::instanceName(slot) + " " + name`; `cableGainId` = stem + (`"_out"` or `"_in"`) + (node+1) + `"_c"` + (cable+1); `cableGainName` = instance name, then the node name if not empty, then `"Cable " + (cable+1)`, then `"Volume"` for an output end or `"Gain"` for an input end, space-separated.

---

## Chapter 2 — Delay time mapping, registration and its tests

This chapter writes the delay-time and registry tests first, then registers every parameter.

Testable under rule 1 (DSP math; registry lookups).

### Declaration — `src/Core/Parameters/DelayTimeMapping.h`

```cpp
#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/EffectConfigs.h"

#include <array>
#include <optional>

/** What a delay's 0..1 Time value means in each time mode. Pure; safe from any thread. */
class DelayTimeMapping
{
public:
    DelayTimeMapping() = delete;

    static constexpr float minMs = 0.1f, maxMs = 5000.0f, centreMs = 250.0f;
    static constexpr float minSamples = 1.0f, maxSamples = 4096.0f, centreSamples = 256.0f;
    static constexpr float minHz = 10.0f, maxHz = 5000.0f, centreHz = 220.0f;

    /** The longest delay any mode produces; the delay's buffer is sized from it. */
    static constexpr double maxSeconds = 8.0;

    /** One tempo division: its label and its length in quarter-note beats. */
    struct Division
    {
        const char* label;
        double beats;
    };

    static constexpr int divisionCount = 21;

    /** 1/64T, 1/64, 1/64D, 1/32T ... 1/2D, 1 Bar, 2 Bars, 4 Bars; a plain 1/N is 4/N beats, T is two thirds of it and D is half again. */
    [[nodiscard]] static const std::array<Division, divisionCount>& divisions();

    /** The division index `normalised` selects: round(normalised * (divisionCount - 1)). */
    [[nodiscard]] static int divisionIndex(float normalised) noexcept;

    /** The delay in seconds, clamped to 0..maxSeconds; `bpm` is read only in Synced, `sampleRate` only in Samples. */
    [[nodiscard]] static double seconds(DelayTimeMode mode, float normalised, double bpm, double sampleRate) noexcept;

    /** "250 ms", "1/8D", "256 smp", "220 Hz". */
    [[nodiscard]] static juce::String format(DelayTimeMode mode, float normalised);

    /** The 0..1 value `text` names in `mode`, or nullopt; a bare number reads in the mode's own unit. */
    [[nodiscard]] static std::optional<float> parse(DelayTimeMode mode, const juce::String& text);
};
```

- Milliseconds, Samples and Frequency each map through a `juce::NormalisableRange<float>(min, max)` with `setSkewForCentre(centre)`; Samples rounds to a whole number; Frequency's seconds are `1 / hz`.
- Synced seconds are `divisions()[divisionIndex(v)].beats * 60 / bpm`.
- `format` uses `ParameterFormats::format(Unit::Milliseconds, ms, adaptiveDecimals)` for Milliseconds and `ParameterFormats::format(Unit::Hertz, hz, adaptiveDecimals)` for Frequency.

### Registration — `ParameterRegistry`

- Include `"Core/Parameters/EffectParameterSpecs.h"` and `"Core/Parameters/DelayTimeMapping.h"`.
- At the end of `createParameterLayout()`, after glide, loop `EffectConfigs::types` in order, every set of each type (`EffectConfigs::slotOf(type, set)`), and push with `ParameterScope::Effects`:
  1. every row of `specsFor(type)` in table order, built like the existing floats: a `NormalisableRange<float>(min, max, step)`, `setSkewForCentre(skewCentre)` unless it is `noSkew`, and the unit's attribute factory (`milliseconds(selfRef, tempo, adaptiveDecimals)`, `hertz(selfRef, adaptiveDecimals)`, `decibels`, `percent`, `normalised`, `semitones` with `decimalsForStep(step)`);
  2. then every input node's eight cable gains, then every output node's eight, as decibel floats over the `cableGain*` range.
- A delay-time row instead gets `juce::AudioParameterFloatAttributes().withStringFromValueFunction(...)` and `.withValueFromStringFunction(...)` that read a **mode cell** (below), call `DelayTimeMapping::format` / `parse`, and fall back to the parameter's current value on a failed parse, as `SelfRef` does elsewhere.
- Declare in the header, beside `parameterScopes` and before `apvts`:

```cpp
/**
    One cell per delay instance holding the address of that instance's time-mode value, so Time can print in its mode.

    Filled by bindModeSources() once the domain state exists; until then Time prints in milliseconds.
*/
using ModeCell = std::shared_ptr<std::atomic<const std::atomic<float>*>>;
std::vector<std::pair<int, ModeCell>> delayTimeModeCells;   // (slot, cell)
```

and public:

```cpp
/**
    Points every delay Time parameter at its instance's time mode, so the host and the popup print it in that mode.

    Message thread, once, from the processor's constructor body; `domainState` must outlive this registry.
*/
void bindModeSources(const DomainStateRegistry& domainState);
```

- `bindModeSources` stores `domainState.getRawPointer(domainState.resolve(EffectConfigs::optionID), slot)` into each cell.
- `AddictiveAudioProcessor`'s constructor body calls `registry.bindModeSources(domainState);` after the three `addSource` calls.
- The header comment's "twenty-one entries" note on `parameterScopes` becomes "about 1,840 entries"; it stays a vector, since it is walked whole and looked up only by tests.

### `EffectsPatch` IDs

- `parameterIdsOf(slot)` returns every `parameterId(slot, i)` for its type's table, then every cable gain ID of its nodes.
- `cableGainParameterId(node, isOutput, cable)` returns `EffectParameterSpecs::cableGainId(node.slot, isOutput, node.node, cable)`.

### Test — `src/Tests/UnitTests/EffectsDspTests.cpp`

`class EffectsDspTests : public juce::UnitTest`, `juce::UnitTest("Effects DSP", "Core")`, `static EffectsDspTests effectsDspTests;`. Later effect plans add their own `beginTest`s here.

- `beginTest("Delay time reads 250 ms, 1/8, 256 samples and 220 Hz at its centre")`: `seconds(mode, 0.5f, 120.0, 48000.0)` is 0.25 s, 0.25 s (1/8 at 120 BPM), 256/48000 s and 1/220 s, each within 1e-6.
- `beginTest("Delay time reaches each mode's bounds")`: 0 and 1 give 0.1 ms and 5000 ms, 1/64T and 4 Bars, 1 and 4096 samples, 10 Hz and 5000 Hz; 4 Bars at 20 BPM clamps to `maxSeconds`.
- `beginTest("Delay time text round-trips in every mode")`: for v in {0, 0.25, 0.5, 0.75, 1}, `parse(mode, format(mode, v))` lands within the display's rounding of v (Synced exactly on the same division).

### `ParameterRegistryTests` additions

- `beginTest("every effect instance owns its own parameters and cable gains")`: for every slot, every `parameterId` and `cableGainId` resolves through `getRawParameterPointer` and its scope is `Effects`.
- The "amp envelope is Modulation and everything else is Oscillator1" test's final loop is unaffected; its title stays true for the IDs it lists.

### Checkboxes

- [x] Write `EffectsDspTests.cpp` and the `ParameterRegistryTests` addition as specified.
- [x] In `docs/conventions.md` → Testing rule 5, append "It was raised to 56 on 2026-10-16 for the effects set's `EffectsDspTests`."
- [x] Write `DelayTimeMapping.h` as declared and its `.cpp`.
- [x] Register the effect parameters and cable gains, add `bindModeSources()`, and call it from the processor.
- [x] Fill in `EffectsPatch::parameterIdsOf()` and `cableGainParameterId()`.
- [x] Run `python scripts/run_unit_tests.py --filter "Effects DSP"`, then `--filter ParameterRegistry`, then `--filter "Effects patch"`; all must pass.
- [x] Commit `feat(effects): per-instance effect parameters and cable gains`.

---

## Chapter 3 — Modulation targets

This chapter numbers and binds every effect target.

Testable under rule 1 (registry lookups): `ModulationTargetsTests` is extended, no new file.

### `ModulationTargets.h` additions (inside `class ModulationTargets`)

```cpp
static constexpr int effectTargetBase      = 8192;
static constexpr int effectTypeStride      = 1024;  // effectInstanceCap * effectInstanceStride
static constexpr int effectInstanceStride  = 128;
static constexpr int effectParamCapacity   = 80;    // offsets 0..79: the type's table, in order
static constexpr int effectBypassOffset    = 80;
static constexpr int effectCableGainOffset = 88;    // + nodeOrdinal * cablesPerNode + cable; inputs first, then outputs
static constexpr int effectCableMuteOffset = 112;   // + cable, the one output node
static constexpr int effectCableSoloOffset = 120;   // + cable

/** The first number `slot` owns. */
[[nodiscard]] static constexpr int effectInstanceBase(int slot) noexcept
{
    return effectTargetBase + (int) EffectConfigs::typeOfSlot(slot) * effectTypeStride
           + EffectConfigs::setOfSlot(slot) * effectInstanceStride;
}

[[nodiscard]] static constexpr ModTarget effectParamTarget(int slot, int index) noexcept;
[[nodiscard]] static constexpr ModTarget effectBypassTarget(int slot) noexcept;
[[nodiscard]] static constexpr ModTarget effectCableGainTarget(int slot, bool isOutput, int node, int cable) noexcept;
[[nodiscard]] static constexpr ModTarget effectCableMuteTarget(int slot, int cable) noexcept;
[[nodiscard]] static constexpr ModTarget effectCableSoloTarget(int slot, int cable) noexcept;

/** The last number the effect family can produce: Filter's last instance's last solo. */
static constexpr int largestEffectTargetNumber =
    effectTargetBase + ((int) EffectType::Filter + 1) * effectTypeStride - 1;
```

- `effectCableGainTarget`'s node ordinal is `node` for an input and `info(type).inputNodes + node` for an output.
- `largestTargetNumber` becomes `std::max(<the existing insert expression>, largestEffectTargetNumber)`.
- Add `static_assert(Constants::effectInstanceCap * effectInstanceStride <= effectTypeStride)`, `static_assert((EffectConfigs::maxInputNodes + EffectConfigs::maxOutputNodes) * EffectConfigs::cablesPerNode <= effectCableMuteOffset - effectCableGainOffset)`, and `static_assert(EffectConfigs::maxOutputNodes == 1)` (the mute and solo offsets assume one output node).
- `ModulationTargets.h` includes `"Core/Parameters/EffectConfigs.h"`.
- `DomainStateConfigs::modAssignmentLaneMax` becomes `32768.0f`; its comment's "largest declared ModTarget" stays true.

### `ModulationRouter` changes

- Add, private: `void bindEntryElement(ModTarget target, const juce::String& entryID, int element, const juce::String& displayName);` — `bindEntry` becomes a call to it with element 0, and the base pointer is `domainState.getRawPointer(handle, element)`.
- At the end of the constructor's bindings, for every slot of every type: each table row → `bindParameter(effectParamTarget(slot, i), parameterId(slot, i))`; when the type has both inputs and outputs, `bindEntryElement(effectBypassTarget(slot), EffectConfigs::bypassID, slot, instanceName(slot) + " Bypass")`; every cable gain → `bindParameter`; and for each output cable `c`, `bindEntryElement` onto `cableMuteID` / `cableSoloID` at `outputCableIndex(slot, 0, c)` named `instanceName(slot) + " Cable " + (c+1) + " Mute"` / `" Solo"`.
- The `bindingIndexForTarget` comment's "200 ints" becomes "about 18,400 ints, still cheaper than a hash on the audio thread".

### `ModulationTargetsTests` additions

- `declaredNumbers()` also returns every effect target of every slot.
- `beginTest("every effect helper stays inside its own instance")`: each slot's numbers lie in `[effectInstanceBase(slot), effectInstanceBase(slot) + effectInstanceStride)`.
- The existing "no two declared targets share a number" and "largest number" tests then cover the effect family unchanged.

### Checkboxes

- [x] Write the `ModulationTargetsTests` additions.
- [x] Add the target numbering, the router bindings and `bindEntryElement()`.
- [x] Run `python scripts/run_unit_tests.py --filter ModulationTargets`, then `--filter ModulationRouter`; both must pass.
- [x] Commit `feat(effects): effect parameters, bypass, mute and solo as modulation targets`.

---

## Chapter 4 — Whole-suite check

This chapter proves the larger parameter list loads, saves and renders as before.

Not testable beyond the suites.

### Checkboxes

- [x] Run `python scripts/run_unit_tests.py`; everything that passed before must pass.
- [x] Run the three null-test files; every case must report what it did before (presets are matched by ID, so the new parameters load at their defaults).
- [x] Run `python scripts/run_benchmark.py --compare` and record the five CPU figures in Status (the router binds ~2,700 targets but drives only assigned ones).
- [x] Run `python scripts/run_pluginval.py`; it must pass at strictness 5, and its run time goes into Status.

---

## Chapter 5 — Documentation

This chapter records the numbering and the ID scheme.

Not testable: documentation.

### Checkboxes

- [x] Append to `docs/conventions.md` → "Parameter, modulation & serialization architecture": "**Effect parameter IDs are `{type}{set}_{key}`, and cable gains `{type}{set}_{in|out}{node}_c{cable}`, all 1-based and frozen (settled 2026-10-16).**"
- [x] Add `EffectParameterSpecs`, `DelayTimeMapping` and `EffectsDspTests` to `docs/structure.md`, one line each.
- [x] Add to `docs/glossary.md`: "### Mode cell" — "A per-delay pointer the registry fills once domain state exists, so a Time parameter prints in its instance's time mode."
- [x] Write `docs/human-documentation/src/Core/Parameters/EffectParameterSpecs.md` and `DelayTimeMapping.md`; the first records the rejected generic `fxN_pK` blocks and the developer's reason (fully automatable effects).
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; both must report zero findings.
- [x] Mark this plan finished in Status, make fx-4 active, and commit `docs: effect parameter IDs and target numbering`.
