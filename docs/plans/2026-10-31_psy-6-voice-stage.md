# psy-6: Per-voice insert stage

⛔ Do not start until psy-5 is finished; order: psy-1 to psy-8.

Adds a stage where an insert computes its response per voice every chunk, so Hz, keytrack and per-note envelopes work.

Design: `docs/plugin-vision.md` §22.8 "Per-voice inserts".

## Status

- FINISHED: all four chapters.
- Benchmark: every case at or under baseline, from -0.2 % to -20.6 %, since no insert is per-voice yet.
- Drift: the engine tests live in `OvertoneCookTests.cpp`, because the suite sits at its cap of 61 files, with `OvertoneEngine::replaceInsert()` as the seam that injects a stub.
- Drift: `createEditor` also takes `HarmonicChainState& chain`, and `HarmonicChainState::readParams()` feeds both previews.
- Drift: `InsertParameterEditable` also overrides `getLabel()` and `getNormalisableRange()`, or typed Hz would clamp to 1.
- Drift: a response also recomputes on a moved Hz offset, through `responseOffset`.
- Drift: `harmonicHz` reports 0 above Nyquist as well as for a silent harmonic.
- Not covered: a per-voice modulated parameter differing by voice has no test case, and rests on the `valueFor(note.voiceIndex)` reads.
- Not covered: `LayoutLintTests` sees no `InsertParamsEditorComponent` until psy-7 ships a type that opens one.

## Files to be touched

| File | Change |
|---|---|
| `src/Generate/Overtone/Inserts/HarmonicInsert.h` | Voice response interface, options. |
| `src/Generate/Overtone/Inserts/InsertLibrary.h` | Parameter specs, wider editor and preview signatures. |
| `src/Generate/Overtone/Inserts/HarmonicChainState.h/.cpp` | Options, default-seeding `place()`. |
| `src/Core/Parameters/DomainStateConfigs.h` | `chainOptionsID`. |
| `src/Core/Parameters/DomainStateRegistry` declarations | Options entry per generator. |
| `src/Generate/Overtone/OvertoneEngine.h/.cpp` | The stage. |
| `src/Generate/Overtone/Units/InsertSlotComponent.h/.cpp` | Seeds parameters, preview repaint. |
| `src/Generate/Overtone/Units/InsertParamsEditorComponent.h/.cpp` | New shared editor. |
| `src/Generate/Overtone/Inserts/InsertParameterEditable.h/.cpp` | New display adapter. |
| `src/Generate/Overtone/Inserts/RemapInsert.h/.cpp`, `src/Tests/UnitTests/Stub*.h` | New signatures. |
| `src/Tests/UnitTests/OvertoneEngineVoiceResponseTests.cpp` | New. |

## Layout spec

`InsertParamsEditorComponent` in the 520 × 300 floating window, with 278 of content under the 22 title bar.

| Element | Box | Margin | Padding | Font | Text |
|---|---|---|---|---|---|
| Option menu | 120 × 24 | 8 between, 8 from the edges | | as the Filter editor | "Low Pass", "24 dB" |
| Graph | 504 × 118 | 8 above | | | |
| Knob cell | 72 × 80, row centred | 8 above, 0 between | | as `EffectKnobCellComponent` | spec name |

- Sum down: 8 + 24 + 8 + 118 + 8 + 80 + 8 = 254 of 278, and the 24 left falls under the knobs.
- Sum across the knobs: 5 × 72 = 360 of 504.
- A type with no options drops the menu row and its gap, and the graph takes those 32.

## Chapter 1: Interface

`apply()` stays for the shared cook, and a per-voice insert answers `respondsPerVoice()` and leaves the arrays alone there.

```cpp
// HarmonicInsert.h
/** How many menu choices a block stores: type and slope lanes. */
inline constexpr int insertOptionCount = 2;

// InsertParams gains:
std::array<int, insertOptionCount> options {};

/** What one voice's insert needs to know; arrays run to `harmonicCount`. */
struct VoiceResponseInput
{
    const std::array<double, Constants::harmonicAmount>& harmonicHz;
    int harmonicCount = 0;
    double sampleRate = 44100.0;

    /** The voice's pitch in MIDI notes. */
    double note = 60.0;
};

/** One insert's result for one voice. */
struct VoiceResponse
{
    /** Multiplied into each harmonic's volume; they arrive at 1. */
    std::array<float, Constants::harmonicAmount>& gains;

    /** Added to each harmonic's phase, in cycles; they arrive at 0. */
    std::array<float, Constants::harmonicAmount>& phases;

    /** Added to each harmonic's onset, in cycles, read at note start only; they arrive at 0. */
    std::array<float, Constants::harmonicAmount>& onsetCycles;
};

// HarmonicInsert, public
/** Whether this effect's response depends on the voice, which keeps it out of the shared cook's dirty check. */
[[nodiscard]] virtual bool respondsPerVoice() const noexcept { return false; }

/** Folds this effect's response for one voice into `response`; audio thread, allocates nothing. */
virtual void applyToVoice(const VoiceResponseInput& input, const InsertDepths& depths, const InsertParams& params,
                          VoiceResponse& response) const noexcept;
```

```cpp
// InsertLibrary.h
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

// InsertDescription replaces parameterNames with:
std::vector<InsertParamSpec> parameters;

/** The stored values and labels option `lane` offers given lane 0's value; null when the effect has no menus. */
std::vector<std::pair<int, juce::String>> (*optionChoices)(int lane, int firstOption) = nullptr;

/** Whether the editor adds a knob for the phase depth, named Amount. */
bool showsPhaseDepth = false;

// PreviewPainter gains `const InsertParams& params` after `state`.
// createEditor gains `ParameterRegistry& registry, ModulationUiState* modulation`.

// HarmonicChainState, public
/** As place(), then writes `description`'s parameter defaults and clears the options. */
void place(int block, int insertType, const InsertDescription& description);

/** Block `block`'s option in `lane`; 0 out of range. */
[[nodiscard]] int getOption(int block, int lane) const;

/** Sets it; out of range does nothing. */
void setOption(int block, int lane, int value);

// DomainStateConfigs, public
/** Each block's menu choices, chainSlotCount elements of stride 2, cleared by remove(). */
static inline juce::String chainOptionsID = "osc1_chain_options";
```

- [x] Test first: `place` with a description writes each default through the parameter, and `remove` clears options.
- [x] Add the declarations, update `RemapInsert`, `StubHarmonicInsert` and `StubInsertLibrary`, and have the slot pass its description to `place`.
- [x] Read `chainOptionsID` into `InsertSlot::params.options`, and add its version to `ChainInputs`.

## Chapter 2: Engine

Volume multiplies and phase adds, so a response commutes with the shared inserts, and only the ratios it sits after matter, so the cook snapshots those.

```cpp
// OvertoneEngine, private
/** The ratios as they stood at each per-voice block's position, written by the cook. */
std::array<std::array<float, Constants::harmonicAmount>, ParameterConfigs::insertBlockCount> ratiosAtBlock {};

/** The blocks holding a live per-voice insert, in chain order, rebuilt by the cook. */
std::array<int, ParameterConfigs::insertBlockCount> voiceBlocks {};
int voiceBlockCount = 0;

/** Bumped by every cook, so each voice knows its response is stale. */
std::uint32_t cookGeneration = 0;

/** Recomputes `note`'s response when any input moved and pushes it; returns whether its phases moved. */
bool refreshVoiceResponse(VoiceHarmonics& note) noexcept;

// VoiceHarmonics gains:
std::array<float, Constants::harmonicAmount> responseGains {}, responsePhases {}, responseOnsets {};

/** Each block's eight reads at the last refresh. */
std::array<std::array<float, 3 + ParameterConfigs::insertParamCount>, ParameterConfigs::insertBlockCount> responseInputs {};
double responseFrequency = 0.0;
std::uint32_t responseGeneration = 0;

// cookHarmonicArrays gains a last parameter:
std::array<std::array<float, Constants::harmonicAmount>, ParameterConfigs::insertBlockCount>* ratiosAtBlock
```

- [x] Test first with a stub per-voice insert: gains reach `note.volumes`; two voices at different pitches get different responses; a per-voice modulated parameter differs by voice; an unchanged chunk computes nothing, counted by the stub; a ratio remap ahead of the block shows in `harmonicHz` and one after it does not.
- [x] Test first: a stub with phases reseeds only when phases moved, and one with onsets delays a note start but never a sounding note.
- [x] In `cookHarmonicArrays`, copy the ratios into `ratiosAtBlock[block]` and skip `apply()` for a `respondsPerVoice()` block.
- [x] In `recookArrays`, rebuild `voiceBlocks` from `readChainOrder()` and `readInsertBlocks()`, and bump `cookGeneration`.
- [x] In `chainInputsChanged()`, write 0 for a per-voice block's eight values, so its modulation never recooks.
- [x] In `beginSegment()`, after the tuning check, call `refreshVoiceResponse` for each started note, and when it returns true set `phasesNeedReseed` and call `retuneHarmonics(note, note.frequency)`.
- [x] Inside it, read depths through `insertDepthsFrom`, parameters by `valueFor(note.voiceIndex)`, and compare with `responseInputs`, `responseFrequency` and `responseGeneration`.
- [x] Build `harmonicHz` from `ratiosAtBlock` plus `offsetFor`, leaving out harmonics whose cooked volume is 0.
- [x] Write `note.volumes[h] = cookedVolumes[h] * responseGains[h]`, and `note.phases[h]` as `rotatedPhaseCycles(...) + responsePhases[h]`.
- [x] Call it from `initialiseNote()` before onsets are read, adding `responseOnsets`, and from `applyCookedArraysToActiveNotes()`, and skip the stage whenever `voiceBlockCount` is 0.
- [x] Run null tests; nothing may move.

## Chapter 3: Editor

```cpp
// src/Generate/Overtone/Inserts/InsertParameterEditable.h
/** A block's 0..1 parameter shown and typed in `spec`'s units. */
class InsertParameterEditable final : public ApvtsEditableParameter
{
public:
    InsertParameterEditable(juce::RangedAudioParameter& parameter, InsertParamSpec spec);

    /** The display value of `normalised`, geometric when the spec is logarithmic. */
    [[nodiscard]] float displayValue(float normalised) const noexcept;

    [[nodiscard]] juce::String getName(int maximumLength) const override;
    [[nodiscard]] juce::String getTextForValue(float normalised, int maximumLength) const override;
    [[nodiscard]] float convertTo0to1(float plain) const override;

private:
    InsertParamSpec spec;
};

// src/Generate/Overtone/Units/InsertParamsEditorComponent.h
/** An insert's graph, option menus and one knob cell per parameter, in a floating window. Message thread. */
class InsertParamsEditorComponent final : public BaseComponent, private juce::Timer
{
public:
    /** Every reference must outlive this; `modulation` may be null. */
    InsertParamsEditorComponent(const InsertDescription& description, HarmonicChainState& chain, ParameterRegistry& registry,
                                DomainStateRegistry& domainState, DomainStateWatcher& watcher,
                                ModulationUiState* modulation, int block, int generator);

    /** Stops the graph timer and removes every watch. */
    ~InsertParamsEditorComponent() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    /** The Layout spec's size. */
    [[nodiscard]] juce::Rectangle<int> getPreferredBounds() const;

private:
    /** 30 Hz: repaints the graph when a value moved. */
    void timerCallback() override;
};
```

- [x] Test first: a value on 20 × 1000^p round-trips through `displayValue` and `convertTo0to1`, and typed 1000 lands at its normalised value.
- [x] Build the editor from `KnobComponent(EditableParameter&)` and `TextLabelDraggableComponent`, wired to `generatorTarget(generator, insertParamTarget(block, index))`, and to `insertDepthPhaseTarget(block)` for Amount.
- [x] Read the block's parameters and options into an `InsertParams` for `paintPreview`, in the editor and in the slot, repainting the slot through one `juce::ParameterAttachment` per parameter.

## Chapter 4: Close

- [x] Run `LayoutLintTests`, every unit test and null tests, run the benchmark with `--compare`, and record it in Status.
- [x] Update `docs/structure.md`, add "Per-voice insert" to `docs/glossary.md`, append human docs without reading them, run `check_comments.py`, and commit `feat(generate): per-voice insert stage`.
