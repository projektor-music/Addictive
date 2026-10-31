# gm-5: Signal path

⛔ Do not start until gm-4 is finished; order: gm-1 to gm-12.

Builds generators → slots → output cells → eight stereo buses → eight Audio Ins, with no UI yet.

Design: `docs/plugin-vision.md` §4.2 "Demo slice"; stereo: `docs/overviews/2026-10-31_stereo-mono-research.md`.

## Status

- **Finished** 2026-10-31.
- Last completed: chapter 4.
- Next: nothing in this plan.
- Drift: Audio Ins stack 25 canvas units apart around Audio Out, because `LayoutLintTests` fails the 90-unit stack on the shortest canvas; `finishVoice(voice, numSamples)` now fills double channels and a new `writeSegment(buses, offset, numSamples)` writes them, so voices sum in doubles; `beginSegment()` and `beginVoice()` take no length; test presets were migrated by script rather than regenerated, keeping their settings.
- Null tests: every baselined case passes except the aliasing case, which needs its hand flip; cases with no approved baseline report NEW.
- Screenshot: `EffectsCanvas` baseline approved for the eight Audio Ins.
- Benchmark `--compare`: #0 0.44% (+30.6%), #1 1.47% (+10.4%), #2 6.39% (+10.4%), #3 0.47% (+18.5%), #4 6.44% (+8.9%), #5 10.16% (no baseline).

## Files to be touched

| File | Change |
|---|---|
| `src/Core/Util/Constants.h` | `outputBusCount` = 8, `matrixSlotCount`. |
| `src/Core/Parameters/MixConfigs.h` | New: ids, ranges, defaults. |
| `src/Core/Parameters/ParameterScope.h` | `Mix`. |
| `src/Core/Parameters/ParameterRegistry.cpp`, `DomainStateConfigs.h` | The mix parameters and entries. |
| `src/Core/Parameters/EffectConfigs.h` | Slot asserts 58 → 65 and 464 → 520, the seven extra Audio In positions. |
| `src/Modulation/ModulationTargets.h`, `ModulationRouter.cpp`, `Matrix/ModTargetPath.cpp` | The mixer family. |
| `src/Mix/MixerEngine.h/.cpp` | New: the per-voice path. |
| `src/Generate/GeneratorBank.h/.cpp` | Renders per voice into the mixer. |
| `src/Effects/Engine/EffectsEngine.h/.cpp` | Sixteen input channels. |
| `src/PluginProcessor.h/.cpp` | Bus buffer, channel count. |
| `src/Core/Presets/PresetFormat.h` | Format version bump. |
| `tests/presets/*.xml` | Regenerated. |
| `src/Tests/UnitTests/MixerEngineTests.cpp` | New: approved as a new suite by the developer. |
| `src/Tests/UnitTests/EffectsEngineTests.cpp`, `EffectsPatchTests.cpp` | Eight buses. |

## Chapter 1: State

```cpp
// MixConfigs.h
/** The mixer's ids, ranges and defaults. */
class MixConfigs
{
public:
    MixConfigs() = delete;

    /** Bits of one generator's output cables, bit N meaning slot M(N+1); ParameterScope::Mix. */
    static inline const juce::String generatorCablesID { "mix_generator_cables" };

    /** Enum[64], source * 8 + destination, ModulationMode. */
    static inline const juce::String cellModeID { "mix_cell_mode" };

    /** Float[64] x stride 4 of unison count, detune cents, blend, spread; written by gm-10. */
    static inline const juce::String unisonID { "mix_unison" };

    /** Bool[8]. */
    static inline const juce::String channelMuteID { "mix_channel_mute" };
    static inline const juce::String channelSoloID { "mix_channel_solo" };

    /** Percent, -100..100, default 0. */
    [[nodiscard]] static juce::String modAmountID(int source, int destination);

    /** Percent, -100..100, default 100 for channel 0 and 0 otherwise. */
    [[nodiscard]] static juce::String sendLevelID(int slot, int channel);

    /** Decibels, -60..6, default 0, skew centre -6. */
    [[nodiscard]] static juce::String channelVolumeID(int channel);

    /** -100 full left to 100 full right, default 0. */
    [[nodiscard]] static juce::String channelPanID(int channel);

    /** Percent, 0 mono to 200, default 100. */
    [[nodiscard]] static juce::String channelWidthID(int channel);

    static inline float levelMin = -100.0f, levelMax = 100.0f, levelStep = 0.1f;
    static inline float volumeMinDb = -60.0f, volumeMaxDb = 6.0f, volumeStepDb = 0.01f, volumeCentreDb = -6.0f;
    static inline float widthMin = 0.0f, widthMax = 200.0f, widthDefault = 100.0f;
};

// Beside ModTarget
enum class ModulationMode { PM, FM, AM, RM };
```

- [x] Add `matrixSlotCount = generatorSlotCount`, set `outputBusCount = 8`, and add `ParameterScope::Mix`.
- [x] Declare the five entries and 152 parameters (64 + 64 + 3 × 8) in a loop; default `generatorCablesID` to `1 << generator` and the modes to PM.
- [x] Add the mixer target family at `mixerTargetBase = 26624`: `modAmountTarget(s, d)` base + 8s + d; `sendLevelTarget(s, c)` base + 64 + 8s + c; `channelTarget(c, offset)` base + 128 + 8c + offset with offsets volume, pan, width, mute, solo.
- [x] Include it in `largestTargetNumber`, and `static_assert` it stays below 28672, the classic depth family's limit.
- [x] Bind them in the router and name them in `ModTargetPath::of()` under folder "Mix".
- [x] Bump the preset format version per §12, since every effect slot moves by seven, and regenerate `tests/presets/` with `--write-default-preset`.

## Chapter 2: Mixer engine

Per voice, generators sum into slots, and slots feed channels through the send levels.

```cpp
// src/Mix/MixerEngine.h
/**
    The per-voice stage from generators to the stereo buses.

    prepare() is off the audio thread; the rest is audio thread and allocates nothing.
*/
class MixerEngine
{
public:
    /** Every reference must outlive this. */
    MixerEngine(DomainStateRegistry& domainState, ModulationRouter& router);

    void prepare(double sampleRate);

    /** Zeroes `buses`, sixteen channels of `numSamples`, and reads this segment's cables. */
    void beginSegment(int numSamples) noexcept;

    /** Zeroes the slots for a voice. */
    void beginVoice(int numSamples) noexcept;

    /** Adds `generator`'s mono `samples` into every slot its cables name. */
    void addGenerator(int generator, const double* samples, int numSamples) noexcept;

    /** Sends the voice's slots through the cells into `buses` from `offset`. */
    void finishVoice(int voice, juce::AudioBuffer<float>& buses, int offset, int numSamples) noexcept;

    /** Whether `generator` has any cable, so an uncabled generator's render can be skipped. */
    [[nodiscard]] bool isCabled(int generator) const noexcept;

private:
    using Segment = std::array<double, Constants::modulationChunkSamples>;

    std::array<Segment, Constants::matrixSlotCount> slots {};
    std::array<Segment, Constants::outputBusCount> channelLeft {}, channelRight {};
    std::array<std::array<ModulatedRead, Constants::outputBusCount>, Constants::matrixSlotCount> sendLevels {};
    std::array<juce::uint8, Constants::generatorSlotCount> cables {};
    DomainStateRegistry::Handle cablesHandle;
    DomainStateRegistry& domainState;
};
```

- [x] Write `MixerEngineTests` first, category `"Core"`, rule 1 DSP: one generator at defaults reaches bus 0 bit-identical; two generators on M1 sum; an uncabled generator is silent; a −100 % send inverts; moving a slot to channel 2 empties bus 0.
- [x] Implement it, with the send as `samples * level / 100`, keeping doubles until the bus.
- [x] In `GeneratorBank`, walk active voices: `beginVoice`, render and `applyOutputStage` for each held cabled generator, `addGenerator`, then `finishVoice`.
- [x] Publish a generator's tap from a per-generator sum kept across voices.
- [x] Change `GeneratorBank::processBlock` to take the sixteen-channel bus buffer and write through `finishVoice()`.

## Chapter 3: Patcher inputs

Each bus feeds its Audio In, and only the first is cabled.

```cpp
// EffectsEngine
/** Runs one chunk-aligned sub-block: `buses` holds sixteen channels in, and channels 0-1 hold the output on return. */
void process(juce::AudioBuffer<float>& buses);
```

- [x] Write the test first in `EffectsEngineTests`: signal on bus 1 alone is silent at default and reaches the output once Audio In 2 is cabled.
- [x] Declare the graph with 16 inputs and 2 outputs, and connect stereo pair `2b` to `audioInSlot(b)` for every bus at `EffectsEngine.cpp:188`.
- [x] Default all eight Audio Ins occupied, stacked at `audioInDefaultX` with `y = 90 * bus`, centred on Audio Out, with row 0 of `fx_cables` the one cable.
- [x] Add a `juce::AudioBuffer<float> busBuffer` of 16 channels sized in `prepareToPlay`; run `process()` on an aliasing sub-block, then copy channels 0-1 to the host buffer, duplicating nothing when the host is stereo and taking channel 0 when mono.
- [x] Remove `stereoScratch`.
- [x] Update the `EffectConfigs` audio-in comment and `Constants::outputBusCount`'s comment, which says 1.
- [x] Have `CanvasKeyboardController`, `EffectFaceComponent` and the add menu treat each Audio In as undeletable, which `EffectsPatch` already does for every Audio In.
- [x] Label each face "Audio In N".

## Chapter 4: Proof

- [x] Run unit and null tests; only preset-format changes may move, and no audio may.
- [x] Run the benchmark with `--compare` and record it in Status.
- [x] Update `docs/structure.md`, add *channel* to `docs/glossary.md`, append human docs without reading them, run `check_comments.py`, and commit `feat(mix): the signal path through slots to eight buses`.
