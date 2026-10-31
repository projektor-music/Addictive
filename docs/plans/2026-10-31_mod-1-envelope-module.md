# mod-1: Envelope module

Adds eight per-voice AHDSR modulators, with Env 1 shown as a fixed rack card until mod-2 makes the rack dynamic.

Design: `docs/plugin-vision.md` §4.5 "Dynamic modulators".

## Status

- **Finished** 2026-10-31; mod-2 is now the active plan.
- Last completed: chapter 5.
- Next: nothing.
- Drift: none.

## Files to be touched

| File | Change |
|---|---|
| `src/Core/Util/Constants.h` | Add `modulatorInstanceCap`. |
| `src/Modulation/ModulationTargets.h` | New source ids, envelope targets, extended depth family. |
| `src/Modulation/ModulationRouter.h/.cpp` | Sizes from `sourceIdCount`, envelope bindings, tracked clears. |
| `src/Core/Parameters/DomainStateConfigs.h` | `modAssignmentLaneMax` raised. |
| `src/Core/Parameters/ParameterConfigs.h` | Envelope IDs and sustain constants. |
| `src/Core/Parameters/ParameterRegistry.cpp` | Eight envelopes' parameters. |
| `src/Modulation/Ahdsr/EnvelopeSource.h/.cpp` | **New.** The modulator. |
| `src/Modulation/Ahdsr/AhdsrBinding.h/.cpp` | **New.** Which envelope a card draws. |
| `src/Modulation/Ahdsr/AhdsrComponent.h/.cpp` | Takes a binding. |
| `src/Modulation/Ahdsr/AhdsrGraphComponent.h/.cpp` | Takes a binding. |
| `src/PluginProcessor.h/.cpp` | Owns and registers the eight sources. |
| `src/PluginEditor.h/.cpp` | Env 1 card in the rack. |
| `src/Graphics/Configs/ConfigKeys.h`, `ConfigFactory.cpp` | Envelope card keys. |
| `src/Modulation/ModulationUiState.cpp` | Env 1 row. |
| `src/Modulation/Matrix/ModTargetPath.cpp` | Envelope path. |
| `src/Manual/ManualAnchor.cpp`, `ManualAnchors.h` | Instance ids share one entry. |
| `res/manual/envelope.md`, `res/manual/contents.md` | **New** entry and its place. |
| `src/Tests/UnitTests/ModulationTargetsTests.cpp`, `ModulationRouterTests.cpp`, `ParameterRegistryTests.cpp` | Cases below. |
| `docs/structure.md`, `docs/glossary.md`, `docs/human-documentation/` | Kept in sync. |

## Chapter 1: Frozen numbers

New modulators need ids and target numbers, and saved depth numbers must not move.

- [x] Add to `Constants.h` beside `effectInstanceCap`:

```cpp
/** How many instances of one modulator type a patch can hold. */
static constexpr int modulatorInstanceCap = 8;
```

- [x] Extend `ModulationSourceId` in `ModulationTargets.h`, keeping the three existing values:

```cpp
enum class ModulationSourceId : int
{
    None = 0, AmpEnv = 1, Lfo1 = 2, ModWheel = 3,
    Lfo2 = 4, Lfo3 = 5, Lfo4 = 6, Lfo5 = 7, Lfo6 = 8, Lfo7 = 9, Lfo8 = 10,
    Env1 = 11, Env2 = 12, Env3 = 13, Env4 = 14, Env5 = 15, Env6 = 16, Env7 = 17, Env8 = 18
};
```

- [x] Add to `ModulationTargets`:

```cpp
/** One past the highest declared ModulationSourceId. */
static constexpr int sourceIdCount = (int) ModulationSourceId::Env8 + 1;

/** The depth slots the router allocates per real target. */
static constexpr int routerDepthSlotsPerTarget = sourceIdCount * 4;

/** Where the envelope modulators' numbers start. */
static constexpr int envelopeTargetBase = 2048;

/** The stride between two envelopes: eight numbers in use, doubled for room. */
static constexpr int envelopeTargetStride = 16;

enum EnvelopeTargetOffset { envAttackOffset = 0, envHoldOffset, envDecayOffset, envSustainOffset, envReleaseOffset,
                            envAttackTensionOffset, envDecayTensionOffset, envReleaseTensionOffset, envOffsetCount };

/** Envelope `instance`'s value at `offset`. @param instance 0-based. */
[[nodiscard]] static constexpr ModTarget envelopeTarget(int instance, int offset) noexcept;

/** Envelope `instance`'s source id. @param instance 0-based. */
[[nodiscard]] static constexpr ModulationSourceId envelopeSource(int instance) noexcept;

/** LFO `instance`'s source id. @param instance 0-based. */
[[nodiscard]] static constexpr ModulationSourceId lfoSource(int instance) noexcept;

/** `source`'s 0-based envelope instance, or -1 for any other modulator. */
[[nodiscard]] static constexpr int envelopeInstanceOf(ModulationSourceId source) noexcept;

/** `source`'s 0-based LFO instance, or -1 for any other modulator. */
[[nodiscard]] static constexpr int lfoInstanceOf(ModulationSourceId source) noexcept;

/** Where depth numbers for source ids at or above depthSourceStride start, keeping every earlier number frozen. */
static constexpr int extendedDepthOffset = 524288;

/** Depth numbers per real target in the extended family: source ids 4..31, four occurrences each. */
static constexpr int extendedDepthSlotsPerTarget = 112;
```

- [x] `lfoSource(0)` returns `Lfo1`, and `lfoSource(n)` returns id `3 + n` above that.
- [x] Change `depthTargetFor()` so a source id below `depthSourceStride` keeps today's formula, and any other returns `extendedDepthOffset + target * extendedDepthSlotsPerTarget + (source - depthSourceStride) * maxAssignmentsPerPair + occurrence`.
- [x] Change `depthBaseTargetOf()`, `depthSourceOf()` and `depthOccurrenceOf()` to branch on `(int) target >= extendedDepthOffset` and invert that formula.
- [x] Set `largestDepthTargetNumber` to the extended family's last number, and add `static_assert`s that the classic family ends below `extendedDepthOffset`, `sourceIdCount` fits the extended family, and an envelope's last number stays below `effectTargetBase`.
- [x] Raise `DomainStateConfigs::modAssignmentLaneMax` to `4194304.0f`.
- [x] In `ModulationRouter`, set `sourceSlotCount` to `ModulationTargets::sourceIdCount`.
- [x] Make `depthSlotOf()` multiply by `routerDepthSlotsPerTarget`, and size `depthBindingFor` and `depthBases` from it.
- [x] In `bindDepthTargets()`, `refreshAssignments()` and `depthFor()`, replace `depthSourceStride` with `sourceIdCount`.
- [x] In `indexFor()`, return -1 for a depth target whose decoded source is at or above `sourceIdCount`.
- [x] Add two private members, reserved to `Constants::maxModulationAssignments` in the constructor, so a rebuild clears only what the last one wrote:

```cpp
// The depth slots and bindings the last rebuild wrote, because a full clear would cost every target on the audio thread.
std::vector<size_t> writtenDepthSlots;
std::vector<int> countedBindings;
```

- [x] In `refreshAssignments()`, replace the full `depthBases` and `assignmentCounts` loops with loops over those two vectors, clear them, and refill them as the rebuild writes.
- [x] Test first in `ModulationTargetsTests`: `depthTargetFor(AmpEnv, Osc1_Cent, 1)` still equals its pre-change number, and a depth target round-trips for `Lfo1`, `ModWheel`, `Lfo2` and `Env8`.
- [x] Test first in `ModulationRouterTests`: a depth assignment scaling an `Env8` fake's assignment resolves, and removing it restores the plain depth.
- [x] Commit.

## Chapter 2: Parameters

Each envelope needs its own automatable values, since its stages are what a producer sweeps.

- [x] Add to `ParameterConfigs.h`, after the tensions, and replace the "slot-numbered when they arrive" comment with one line naming these:

```cpp
/** Envelope `instance`'s parameter IDs, 0-based, numbered like the insert blocks' so one loop cannot pair the wrong two. */
static juce::String envAttackID(int instance);
static juce::String envHoldID(int instance);
static juce::String envDecayID(int instance);
static juce::String envSustainID(int instance);
static juce::String envReleaseID(int instance);
static juce::String envAttackTensionID(int instance);
static juce::String envDecayTensionID(int instance);
static juce::String envReleaseTensionID(int instance);

/** Sustain as a percentage of full level, default 0 so a fresh envelope falls away and is audible once assigned. */
static inline float envSustainMinPercent = 0.0f;
static inline float envSustainMaxPercent = 100.0f;
static inline float envSustainStepPercent = 0.01f;
static inline float envSustainDefaultPercent = 0.0f;
```

- [x] Each ID is `"env" + juce::String(instance + 1) + <stage>`, with stage names `Attack`, `Hold`, `Decay`, `Sustain`, `Release`, `AttackTension`, `DecayTension`, `ReleaseTension`.
- [x] In `ParameterRegistry.cpp`, directly after the LFO rate, loop `Constants::modulatorInstanceCap` times under `ParameterScope::Modulation`, pushing eight parameters per instance.
- [x] Their display names are `"Env <n> Attack"`, `"... Hold"`, `"... Decay"`, `"... Sustain"`, `"... Release"`, `"... Attack Curve"`, `"... Decay Curve"`, `"... Release Curve"`.
- [x] The four times reuse `makeEnvelopeTimeRange()`, the amp envelope's minima and defaults, and `ParameterFormats::milliseconds()` with `adaptiveDecimals`.
- [x] Sustain uses an unskewed `juce::NormalisableRange<float>` over the percent constants and `ParameterFormats::percent()`.
- [x] The tensions reuse `ampEnvTensionRange`, `ampEnvTensionDefault` and `ParameterFormats::normalised()`.
- [x] In the router constructor, after the LFO binds, bind all eight targets of every instance with `bindParameter()`.
- [x] Test first in `ParameterRegistryTests`: every envelope parameter exists, sits in the Modulation scope, and `env8Sustain` defaults to 0.
- [x] Commit.

## Chapter 3: The source

This is the modulator itself, reusing `AhdsrEnvelope` so the drawn and heard curves stay one thing.

- [x] Run `python scripts/new_file.py` for `EnvelopeSource` in `src/Modulation/Ahdsr/`, with this declaration:

```cpp
/**
    One added AHDSR modulator: an envelope per voice, read through the router so its stages can be modulated.

    Threading: prepare() is message thread; every other call is audio thread and allocates nothing.
*/
class EnvelopeSource  : public ModulationSource
{
public:
    /**
        @param router   supplies the eight modulated reads; must have finished binding and outlive this.
        @param instance which envelope this is, 0-based.
    */
    EnvelopeSource(ModulationRouter& router, int instance);

    /** Prepares every voice's envelope and returns it to Idle. */
    void prepare(double sampleRate) override;

    /** Returns every voice to Idle at level 0. */
    void reset() override;

    /** Restarts `voice` from Attack. */
    void noteOn(int voice) override;

    /** Copies `fromVoice`'s envelope to `voice`, so a legato note continues it. */
    void noteOnContinuing(int voice, int fromVoice) override;

    /** Releases `voice` from its current level. */
    void noteOff(int voice) override;

    /** Runs every active voice's envelope for `samples` samples. */
    void advance(int samples, const ModulationContext& context) override;

    /** `voice`'s level, 0..1; zero for a voice out of range. */
    [[nodiscard]] float valueFor(int voice) const noexcept override;

    /** Always true: each voice has its own envelope. */
    [[nodiscard]] bool isPerVoice() const noexcept override { return true; }

private:
    std::array<ModulatedRead, ModulationTargets::envOffsetCount> reads;
    std::array<AhdsrEnvelope, Constants::maxVoices> envelopes;
    std::array<float, Constants::maxVoices> levels {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EnvelopeSource)
};
```

- [x] `advance()` skips an Idle voice after zeroing its level, and otherwise builds one `AhdsrEnvelope::Settings` from `reads[...].valueFor(voice)` with `sustainGain` as the read divided by 100, then calls `nextSample()` `samples` times.
- [x] `noteOnContinuing()` does nothing when the two voices are equal, and validates both with `juce::isPositiveAndBelow`.
- [x] In `PluginProcessor.h`, add below `modWheelSource`:

```cpp
// Built in the constructor body, since an array of non-copyable sources cannot be initialised from a loop in the member list.
std::array<std::unique_ptr<EnvelopeSource>, Constants::modulatorInstanceCap> envelopeSources;
```

- [x] In the constructor body, build each and call `addSource(ModulationTargets::envelopeSource(instance), *envelopeSources[instance])`.
- [x] Test first in `ModulationRouterTests`: a real `EnvelopeSource` rises then falls to its sustain percentage, two voices differ, `noteOff` releases one, and `noteOnContinuing` carries the level.
- [x] Commit.

## Chapter 4: One card for both envelopes

The amp card and an added card differ only in what they bind, so they stay one class.

- [x] Run `python scripts/new_file.py` for `AhdsrBinding` in `src/Modulation/Ahdsr/`, with this declaration:

```cpp
/** Which envelope an AhdsrComponent and its graph draw. */
struct AhdsrBinding
{
    static constexpr int parameterCount = 8;
    static constexpr int stageCount = 5;

    /** Attack, hold, decay, sustain, release, then the three tensions: the graph's own index order. */
    std::array<juce::String, parameterCount> parameterIds;

    /** The five stage targets, in column order. */
    std::array<ModTarget, stageCount> stageTargets;

    /** What the card is called to a screen reader and on its header. */
    juce::String title;

    /** The card's manual entry. */
    juce::String manualAnchor;

    /** Whether sustain is stored in decibels rather than as a percentage. */
    bool sustainInDecibels = true;

    /** A sustain parameter value as a linear level, 0..1. */
    [[nodiscard]] float sustainToLevel(float value) const;

    /** A linear level as a sustain parameter value. */
    [[nodiscard]] float levelToSustain(float level) const;

    /** The anchor amplitude envelope. */
    [[nodiscard]] static AhdsrBinding ampEnvelope();

    /** Added envelope `instance`, 0-based. */
    [[nodiscard]] static AhdsrBinding envelope(int instance);
};
```

- [x] `sustainToLevel()` and `levelToSustain()` use `juce::Decibels` with `ampEnvSustainMinDb` in decibel mode, and divide or multiply by 100 otherwise.
- [x] `AhdsrGraphComponent`'s constructor becomes `AhdsrGraphComponent(ConfigKeys::AhdsrGraphType key, ParameterRegistry& registry, const AhdsrBinding& binding)`, reading `binding.parameterIds` and copying the binding into a member.
- [x] Replace the three decibel conversions at `AhdsrGraphComponent.cpp:191`, `:540` and `:658` with the binding's two functions.
- [x] `AhdsrComponent`'s constructor becomes `AhdsrComponent(ConfigKeys::AhdsrType key, const AhdsrBinding& binding, ParameterRegistry& registry, ModulationUiState* modulation = nullptr)`.
- [x] Its constructor takes `manualAnchor`, `title`, the five IDs and `stageTargets` from the binding, and calls `getHeader()->setTitle(binding.title)` when a header exists.
- [x] Update the call at `PluginEditor.cpp:155` to pass `AhdsrBinding::ampEnvelope()`.
- [x] Reword both classes' header comments so "the anchor envelope" describes the binding and not the class.
- [x] Not testable: the amp card's behaviour is unchanged and the graph has no pure surface here; chapter 5's `LayoutLintTests` covers the new card.
- [x] Commit.

## Chapter 5: The card on screen

Env 1 appears in the rack so the module can be heard before mod-2 lands.

### Layout spec

All values are at the default window size, and the card is a fixed size, so the minimum window changes nothing inside it.

| Element | Box | Margin | Padding | Font and size |
|---|---|---|---|---|
| Card | 357×204, x after the wheel card + 5 gap, y = rack inset | none | 4 all sides (`EnvelopeCard_Padding`) | none |
| Header | 357×20 at the card's top | none | title offset 5 | header font, ratio 1.0 |
| Graph | 349×100, y 24 | shared `AhdsrGraph` | shared | none |
| Scrollbar strip | 349×10, y 124 | none | none | none |
| Knob slot | 69×34, y 134 | `AhdsrKnob_Margin` | none | none |
| Stage name | 69×14, y 168 | `AhdsrTextLabelStatic_Margin` | none | shared `AhdsrTextLabelStatic` |
| Stage value | 69×18, y 182, ending at 200 | `AhdsrTextLabelDraggable_Margin` | none | shared `AhdsrTextLabelDraggable` |

- [x] Budget: 20 header + 4 + 100 + 10 + 34 + 14 + 18 + 4 is exactly 204, and the 34 knob fills its 34 slot.
- [x] Add `ConfigKeys`: `Envelope` in `AhdsrType`, `EnvelopeHeader` in `HeaderType`, `EnvelopePanel` in `PanelType`, `EnvelopeCard_Padding` in `EdgeType`.
- [x] Add to `ConfigFactory.cpp`:

```cpp
edgeConfigs.emplace(EnvelopeCard_Padding, EdgeConfig(4));

headerConfigs.emplace(EnvelopeHeader,
    HeaderConfig(std::nullopt, std::nullopt, std::nullopt, std::nullopt,
                 "Env", LfoHeader_Text, LfoHeader_OutlineMain,
                 ModulatorAccent_AmpEnv, false, 1.0f, 5, 20));

panelConfigs.emplace(EnvelopePanel,
    PanelConfig(EnvelopeHeader,
                LfoPanel_Background, LfoPanel_OutlineMain, LfoPanel_OutlineAccent,
                LfoPanel_Selected, LfoPanel_BackgroundHover, 1.0f,
                357, 204, EnvelopeCard_Padding));

ahdsrConfigs.emplace(Envelope,
    AhdsrConfig(EnvelopePanel, AhdsrGraph, AhdsrKnob,
                AhdsrTextLabelDraggable, AhdsrTextLabelDraggable_Sustain, AhdsrTextLabelStatic,
                AhdsrScrollBarHorizontal,
                0.57f, 14, 18, 10,
                357, 204, EnvelopeCard_Padding));
```

- [x] Add `{ ModulationSourceId::Env1, "Env 1", ConfigKeys::ModulatorAccent_AmpEnv }` to `getSources()` after `Lfo1`, because the bar shows every row until mod-2.
- [x] In `ModTargetPath::of()`, change the insert branch's bound to `ModulationTargets::envelopeTargetBase`, and add after it: below `effectTargetBase`, answer `{ { "Modulation" }, { env }, { stripParent(name, env) } }` with `env` = `"Env " + (instance + 1)`.
- [x] In `PluginEditor.h`, add `std::unique_ptr<AhdsrComponent> envelopeCard;` beside `lfoCard`, build it with `ConfigKeys::Envelope` and `AhdsrBinding::envelope(0)`, and add it to `modulatorRackContent`.
- [x] In `layoutModulatorDock()`, place it `Constants::modulatorRackInset` after `modWheelCard`, and take `rowWidth` from it.
- [x] Add `inline const juce::String envelope { "envelope" };` to `ManualAnchors.h`.
- [x] In `ManualAnchor::of()`, map a storage ID whose first three letters are `lfo` or `env` and whose fourth character is a digit onto instance 1, so `env3Attack` and `lfo5GridX` read the shared entry.
- [x] Add `res/manual/envelope.md` with a `# Envelope {#envelope}` entry and `## Attack {#env1Attack}`, `{#env1Hold}`, `{#env1Decay}`, `{#env1Sustain}`, `{#env1Release}`, each with Beginner, Advanced and Expert levels in the form `amp-envelope.md` uses.
- [x] Add `envelope.md` to `res/manual/contents.md` above `lfo.md`.
- [x] Run `python scripts/check_comments.py`.
- [x] Update `docs/structure.md` for the two new pairs, add "Envelope (modulator)" to `docs/glossary.md`, and append the design notes to `docs/human-documentation/` for `EnvelopeSource`, `AhdsrBinding` and `ModulationTargets`.
- [x] Run all unit tests behind the rule 6 banner, `LayoutLintTests` included.
- [x] Tick this plan's boxes, set Status to finished, name mod-2 as active, and commit.
