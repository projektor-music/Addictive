# Keyboard strip 6 of 6 — voices, legato and glide

The engine gains a voice limit, mono legato and glide, and the strip's voice section edits them.

## Status

- **Finished.** The whole keyboard set is done; the developer's manual pass is next.
- **Last completed:** chapter 3.
- **Next:** nothing.
- **Drift:** plan 3 found `DomainStateRegistryTests` counts every domain-state entry, so a checkbox now updates it; written against `master` at `6cfdf9a`, assuming plans 1–5 as written.
- **Decisions already taken, so nothing below is open:** voice count is `ParameterScope::Global` integer domain state, 1..32, default 8, and the label reads "1 (Mono)" at one; Legato, the glide-overlap mode (0 = Always, 1 = Overlap, default Always) and Scaled are Global bool domain state; Glide is a Global APVTS param, 0..5000 ms, default 0, skewed so half its travel covers 0–500 ms, and not a modulation target; Legato applies only at one voice and its button is disabled above that; in mono the most recently pressed key that is still held takes over when the sounding key is released (last-note priority, as §7's "follow the established mono module" requires), sliding without a retrigger when Legato is on and retriggering when it is off; glide is linear in semitones, starts from the most recently started voice's current pitch, and advances once per modulation chunk like every other tuning change; a voice count lowered mid-play lets voices above the new limit finish rather than cutting them.
- **Tests:** `OvertoneEnginePitchTests` gains the glide arithmetic; `OvertoneEngineVoiceTests` gains the voice limit and legato; chapter 3 is not testable (layout, rule 2).
- **Null tests:** ran after chapter 2 and no baseline changed; the aliasing case fails only because it needs its hand-flipped flag, and modulation #0 and #2 are still the unapproved baselines from before this set.

## Files to be touched

| File | Chapter | What changes |
|---|---|---|
| `src/Core/Parameters/DomainStateConfigs.h` | 1, 2 | Four entries. |
| `src/Core/Parameters/ParameterConfigs.h`, `ParameterRegistry.cpp` | 2 | `glideTime`. |
| `src/Generate/Overtone/OvertoneEngine.h` / `.cpp` | 1, 2 | Voice limit, held keys, legato, glide. |
| `src/Tests/UnitTests/OvertoneEngineVoiceTests.cpp`, `OvertoneEnginePitchTests.cpp` | 1, 2 | New cases. |
| `src/Keyboard/VoiceSectionConfig.h`, `VoiceSectionComponent.h` / `.cpp`, `VoiceCountEditableParameter.h` / `.cpp` | 3 | New. |
| `src/Keyboard/KeyboardStripConfig.h`, `KeyboardStripComponent.h` / `.cpp` | 3 | Hosts the voice section. |
| `src/Graphics/Configs/ConfigKeys.h`, `ConfigFactory.h` / `.cpp`, `ConfigRegistry.cpp` | 3 | `VoiceSection` family and styles. |
| `src/Tests/UnitTests/ConfigFactoryTests.cpp` | 3 | `VoiceSectionConfig` round trip; `KeyboardStripConfig` rebuild. |
| `docs/structure.md`, `docs/human-documentation/src/…` | 1–3 | New files and sections. |

## 1. Voice limit and mono legato

### `DomainStateConfigs.h`

```cpp
    /** How many voices may sound at once, 1..32; one voice is mono. */
    static inline juce::String voiceCountID = "voice_count";
    static constexpr int voiceCountDefault = 8;

    /** Whether, in mono, a new note continues the running modulations instead of retriggering them. */
    static inline juce::String legatoID = "legato";
```

Declared after the bend ranges: `{ ParameterScope::Global, voiceCountID, Kind::Int, 1, 1, 1.0f, (float) Constants::maxVoices, defaultVoiceCount }` with `const DefaultGenerator defaultVoiceCount = [](int, int) { return (float) voiceCountDefault; };`, and `{ ParameterScope::Global, legatoID, Kind::Bool, 1, 1, 0.0f, 1.0f, alwaysFalse }`.

### `OvertoneEngine`

Private additions:

```cpp
    /** How many slots a note may use: the voice-count entry, clamped to 1..the pool's size. */
    [[nodiscard]] int voiceLimit() const noexcept;

    /** Whether Legato is on and the engine is mono. */
    [[nodiscard]] bool monoLegato() const noexcept;

    /** The most recently pressed key still held, or -1. */
    [[nodiscard]] int mostRecentHeldKey() const noexcept;

    /** Moves the sounding mono voice to `noteNumber` without restarting its envelope or its modulators. */
    void legatoTo(int noteNumber);

    /** noteOn()'s former body: takes a slot within voiceLimit() and starts `noteNumber` from scratch. */
    void startNote(int noteNumber, float velocity);

    DomainStateRegistry::Handle voiceCountHandle;
    DomainStateRegistry::Handle legatoHandle;

    // Per key, the order it was pressed in, 0 while up; what mono falls back to on a release. Audio thread only.
    std::array<juce::uint32, 128> heldKeySequence {};
    juce::uint32 nextHeldSequence = 1;
```

- Both handles are resolved in the constructor.
- `allocateNote()` searches and steals only among `activeNotes[0 .. voiceLimit())`.
- `noteOn()` becomes: remember whether any key was already held; set `heldKeySequence[noteNumber] = nextHeldSequence++`; when `monoLegato()` and slot 0 is active and held, `legatoTo(noteNumber)`; otherwise `startNote(noteNumber, velocity)`.
- `noteOff()` first clears `heldKeySequence[noteNumber]`; when `voiceLimit() == 1` and slot 0 is active, held and on `noteNumber`, and `mostRecentHeldKey()` names another key, that key takes over — `legatoTo()` when Legato is on, `startNote()` with velocity 1 when it is off — and the note-off ends there; otherwise the existing body runs.
- `legatoTo()` sets slot 0's `midiNote` and calls `retuneHarmonics(note, computeTunedFrequency(note.midiNote, note.voiceIndex))`; it calls neither `envelope.noteOn()` nor `router.noteOn()`. (Chapter 2 changes the pitch it retunes to.)
- `prepareToPlay()` clears `heldKeySequence`.

### Checkboxes

- [x] Add to `OvertoneEngineVoiceTests` first, built like "a steal is counted for its block only" with a 32-voice pool: "the voice count limits the pool" — with `voice_count` at 2, notes 60 and 64 steal nothing and 67 steals one; "legato does not steal" — with `voice_count` 1 and `legato` on, holding 60 then playing 62 counts no steal, and with `legato` off the same counts one; "a released mono key hands over to the held one" — with `voice_count` 1, holding 60, playing 62 and then releasing 62 in a later block counts one steal in that block with `legato` off (60 retriggers) and none with it on (60 slides back).
- [x] Add the entries and the engine changes.
- [x] Add a resolve check per new entry to `DomainStateRegistryTests`' "every ID the shipping layout declares resolves" case and raise its count by 2.
- [x] Run the unit suite until green.
- [x] Append to `docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md` "## What legato means here" — "The developer defined legato as a new mono note continuing the running modulations instead of retriggering them, separate from whether it glides."
- [x] Commit `feat(engine): a voice limit and mono legato`.

## 2. Glide

### Parameters and entries

- `ParameterConfigs.h`:

```cpp
    /** Glide time: 0 is off, per octave when Scaled is on. */
    static inline juce::String glideTimeID = "glideTime";
    static inline float glideTimeMinMs = 0.0f;
    static inline float glideTimeMaxMs = 5000.0f;
    static inline float glideTimeStepMs = 0.01f;
    static inline float glideTimeDefaultMs = 0.0f;
    static inline float glideTimeCentreMs = 500.0f;
```

- `ParameterRegistry.cpp`: a "Glide" `juce::AudioParameterFloat` from `NormalisableRange<float>(min, max, step)` with `setSkewForCentre(glideTimeCentreMs)`, formatted with `ParameterFormats::milliseconds(selfRef, tempo, decimalsForStep(glideTimeStepMs))`, `ParameterScope::Global`, appended after the wheels.
- `DomainStateConfigs.h`: `glideOverlapID = "glide_overlap"` ("0 glides every note, 1 only a note overlapping a held one") and `glideScaledID = "glide_scaled"` ("Whether the glide time applies per octave"), both `{ ParameterScope::Global, …, Kind::Bool, 1, 1, 0.0f, 1.0f, alwaysFalse }`.

### `OvertoneEngine`

Public statics, after `bendSemitones()`:

```cpp
    /**
        How many semitones per sample a glide moves, always positive; 0 when there is nothing to glide.

        @param fromPitch  where the glide starts, in MIDI semitones.
        @param toPitch    where it ends.
        @param glideMs    the glide time; per octave when `scaled`.
        @param scaled     whether the time applies per octave rather than to the whole glide.
        @param sampleRate samples per second.
    */
    [[nodiscard]] static double glideRatePerSample(double fromPitch, double toPitch, float glideMs,
                                                   bool scaled, double sampleRate) noexcept;

    /** `pitch` moved toward `target` by `rate * samples`, stopping exactly on the target. */
    [[nodiscard]] static double advanceGlide(double pitch, double target, double rate, int samples) noexcept;
```

- `glideRatePerSample()`: 0 when `glideMs <= 0` or the pitches are equal; otherwise `distance / (timeMs * sampleRate / 1000)` with `distance = |toPitch - fromPitch|` and `timeMs = scaled ? glideMs * distance / 12 : glideMs`.
- `ActiveNote` gains `double pitch = 0.0;` ("The pitch the note sounds at now, in MIDI semitones; differs from midiNote only while gliding.") and `double glideRate = 0.0;`.
- `tunedSemitoneOffset()` and `computeTunedFrequency()` take `double notePitch` in place of `int midiNote`; `computeTunedFrequency()` computes the base as `440.0 * std::pow(2.0, (notePitch - 69.0) / 12.0)`, which equals `getMidiNoteInHertz()` for a whole note, so unglided renders stay bit-identical. Every caller passes `note.pitch`.
- Private additions: `std::atomic<float>* glideTimeValue`, `DomainStateRegistry::Handle glideOverlapHandle, glideScaledHandle;`, and `int lastStartedVoice = -1;` ("The voice most recently started or moved by legato, whose current pitch the next glide starts from.").
- `startNote()` and `legatoTo()` set the note's `pitch` and `glideRate`: the glide applies when the glide time is above 0, `lastStartedVoice` names an active voice, and either Overlap is off or another key was held when the note arrived (always true in `legatoTo()`); then `pitch` is that voice's `pitch` and `glideRate` comes from `glideRatePerSample()`, otherwise `pitch = midiNote` and `glideRate = 0`. Both then set `lastStartedVoice`.
- In `processBlock()`'s chunk branch, after the bend refresh: every active note whose `pitch != midiNote` gets `pitch = advanceGlide(pitch, midiNote, glideRate, chunkLength)`, where `chunkLength` is the value passed to `router.advanceChunk()`.

### Checkboxes

- [x] Add to `OvertoneEnginePitchTests` first, "glide is linear in semitones and scales per octave": `glideRatePerSample(60, 72, 1000, false, 1000)` is 0.012; `(60, 84, 1000, true, 1000)` is 0.012; `(60, 61, 1000, true, 1000)` is 0.012; `(60, 72, 0, false, 1000)` is 0; `advanceGlide(71.9, 72, 0.012, 32)` is 72; `advanceGlide(72.1, 72, 0.012, 32)` is 72; `advanceGlide(60, 72, 0.012, 100)` is 61.2.
- [x] Add the param, the entries and the engine glide.
- [x] Add a resolve check per new entry to `DomainStateRegistryTests`' "every ID the shipping layout declares resolves" case and raise its count by 2.
- [x] Run the unit suite until green.
- [x] Run `python scripts/run_null_tests.py`; list any changed baseline in Status.
- [x] Commit `feat(engine): glide with Always or Overlap and Scaled`.

## 3. The voice section

### Keys and styles

- `ConfigKeys`: enum `VoiceSectionType { VoiceSection, // The keyboard strip's voice and glide controls };`; `ButtonTextType` gains `VoiceToggleButton` ("Legato and Scaled") and `GlideOverlapButton` ("The Always / Overlap switch"); `TextLabelDraggableType` gains `VoiceTextLabelDraggable` ("Voices and Glide"); `TextLabelStaticType` gains `VoiceTextLabelStatic` ("The Voices and Glide captions"); matching `_Background`, `_Outline`, `_Text` / `_ValueDisplay` colour keys and `_Margin` edge keys for each.
- `ConfigFactory.cpp`: `VoiceToggleButton` copies `MusicalScaleToggleButton`'s entry (latching) under its own keys; `GlideOverlapButton` uses `VoiceToggleButton`'s colours and margin with `latching` false; `VoiceTextLabelDraggable` copies `LfoTextLabelDraggable`'s entry; `VoiceTextLabelStatic` copies `MusicalScaleTextLabelStatic`'s entry; each under its own keys.

### `src/Keyboard/VoiceSectionConfig.h`

Same shape as `KeyboardStripConfig`:

```cpp
/** Layout for a VoiceSectionComponent: its widget keys and the widths of its two rows' cells. */
class VoiceSectionConfig
{
public:
    /**
        @param captionKey   Key for the Voices and Glide captions.
        @param valueKey     Key for the two draggable values.
        @param toggleKey    Key for Legato and Scaled.
        @param modeKey      Key for the Always / Overlap button.
        @param captionWidth Width of a caption cell.
        @param valueWidth   Width of a value cell.
        @param toggleWidth  Width of a toggle cell.
        @param modeWidth    Width of the Always / Overlap cell.
        @param rowHeight    Height of each of the two rows.
        @param rowGap       Gap between the rows.
    */
    VoiceSectionConfig(ConfigKeys::TextLabelStaticType captionKey, ConfigKeys::TextLabelDraggableType valueKey,
                       ConfigKeys::ButtonTextType toggleKey, ConfigKeys::ButtonTextType modeKey,
                       int captionWidth, int valueWidth, int toggleWidth, int modeWidth,
                       int rowHeight, int rowGap);

    // One getter per field.

    bool operator==(const VoiceSectionConfig&) const = default;

    [[nodiscard]] static const FieldTable<VoiceSectionConfig>& describeFields();

private:
    ConfigKeys::TextLabelStaticType captionKey;
    ConfigKeys::TextLabelDraggableType valueKey;
    ConfigKeys::ButtonTextType toggleKey;
    ConfigKeys::ButtonTextType modeKey;
    int captionWidth;
    int valueWidth;
    int toggleWidth;
    int modeWidth;
    int rowHeight;
    int rowGap;
};
```

Entry `VoiceSectionConfig(VoiceTextLabelStatic, VoiceTextLabelDraggable, VoiceToggleButton, GlideOverlapButton, 42, 48, 60, 66, 22, 4)`; factory `getVoiceSectionConfig` / `setVoiceSectionConfig` / `voiceSectionConfigs`; registry `addFamily("VoiceSection", …)` after `ViewportVertical`.

### `src/Keyboard/VoiceCountEditableParameter.h`

```cpp
/** The voice-count entry as an editable value, shown as "1 (Mono)" at one voice and as the bare count above. */
class VoiceCountEditableParameter  : public DomainStateEditableParameter
{
public:
    /** As DomainStateEditableParameter's constructor for the voice-count entry, named "Voices", with no unit. */
    VoiceCountEditableParameter(DomainStateRegistry& registry, DomainStateWatcher& watcher,
                                DomainStateRegistry::Handle handle);

    [[nodiscard]] juce::String getTextForValue(float normalised, int maximumLength) const override;
};
```

`getTextForValue()` converts to the plain count and returns `"1 (Mono)"` for 1 and the count otherwise; the base class's parsing already reads a typed "1".

### `src/Keyboard/VoiceSectionComponent.h`

```cpp
/**
    The keyboard strip's voice section, in two rows: Voices, Legato and Always / Overlap; then Glide and Scaled.

    Legato is disabled above one voice, because it only means something in mono. The Always / Overlap
    button flips its own label rather than latching, since one of the two is always chosen.
*/
class VoiceSectionComponent  : public BaseComponent
{
public:
    /** All three references must outlive this. */
    VoiceSectionComponent(ConfigKeys::VoiceSectionType key, ParameterRegistry& registry,
                          DomainStateRegistry& domainState, DomainStateWatcher& watcher);

    /** Drops this component's watches. */
    ~VoiceSectionComponent() override;

    /** Two rows of fixed cells, left-aligned, from the config's widths. */
    void resized() override;

private:
    /** Pushes the three toggles and Legato's enabled state back to the entries; writes nothing. */
    void refreshFromState();

    const VoiceSectionConfig& config;
    DomainStateRegistry& domainState;
    DomainStateWatcher& watcher;

    DomainStateRegistry::Handle voiceCountHandle;
    DomainStateRegistry::Handle legatoHandle;
    DomainStateRegistry::Handle overlapHandle;
    DomainStateRegistry::Handle scaledHandle;

    std::unique_ptr<VoiceCountEditableParameter> voicesEditable;
    std::unique_ptr<ApvtsEditableParameter> glideEditable;

    std::unique_ptr<TextLabelStaticComponent> voicesCaption;
    std::unique_ptr<TextLabelStaticComponent> glideCaption;
    std::unique_ptr<TextLabelDraggableComponent> voicesField;
    std::unique_ptr<TextLabelDraggableComponent> glideField;
    std::unique_ptr<ButtonTextComponent> legatoButton;
    std::unique_ptr<ButtonTextComponent> scaledButton;
    std::unique_ptr<ButtonTextComponent> overlapButton;
};
```

- Labels "Voices", "Glide", "Legato", "Scaled"; `overlapButton`'s label is "Overlap" while the entry is 1 and "Always" while it is 0, and a click writes the other value.
- `legatoButton` and `scaledButton` write their entries from `onToggle`; `refreshFromState()` sets them with `dontSendNotification`, sets `overlapButton`'s label, and calls `legatoButton->setEnabled(voiceCount == 1)` and `legatoButton->setAlpha(voiceCount == 1 ? 1.0f : 0.4f)`.
- Watches on the four entries with the same divisor `MusicalScaleComponent` uses; `refreshFromState()` runs once in the constructor.

### `KeyboardStripConfig` and `KeyboardStripComponent`

- `KeyboardStripConfig` gains `ConfigKeys::VoiceSectionType voiceSectionKey` after `rangeLabelHeight` (parameter, getter, field, member); the entry passes `VoiceSection`.
- The strip owns `std::unique_ptr<VoiceSectionComponent> voices;` built from it with the registries and watcher it already holds, laid into `voiceSection`.

### Checkboxes

- [x] Add a "VoiceSectionConfig" round trip to `ConfigFactoryTests` flipping `rowGap`, and update the `KeyboardStripConfig` rebuild, first.
- [x] Add the keys, styles, config and family.
- [x] Add `VoiceCountEditableParameter` and `VoiceSectionComponent`, and host the section in the strip.
- [x] Run the unit suite until green.
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; both clean.
- [x] Add the new files to `docs/structure.md`; write `VoiceSectionComponent.md` with "## Why Always / Overlap is one button" — "The developer chose one button whose label flips, because one of the two must always be chosen, and "Fingered" was rejected as obscure."; `VoiceCountEditableParameter.md` with "## Why there is no Mono toggle" — "The developer made mono simply one voice, shown as "1 (Mono)", so nothing has to remember a poly count."; and one line in `VoiceSectionConfig.md`.
- [x] Commit `feat(keyboard): the voice section with legato and glide`.
- [x] Tick this plan's boxes and set Status to finished, noting that the whole keyboard set is done and the developer's manual pass is next.
