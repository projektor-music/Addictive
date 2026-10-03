# Keyboard strip 4 of 6 — pitch and mod wheels

Two automatable wheels and the bend's up and down ranges fill the strip's left section, and the engine bends every voice.

## Status

- **Finished.** Plan 5 is now active; plan 6 opens with a ⛔ banner.
- **Last completed:** chapter 2.
- **Next:** nothing; plan 5.
- **Drift:** plan 3 found `DomainStateRegistryTests` counts every domain-state entry, so a checkbox now updates it; written against `master` at `6cfdf9a`, assuming plans 1–3 as written.
- **Decisions already taken, so nothing below is open:** `pitchBend` (−1..1, default 0) and `modWheel` (0..1, default 0) are `ParameterScope::Global` APVTS params and not modulation targets; the up and down ranges are `ParameterScope::Global` integer domain state, 0..48, default 12; host pitch-wheel messages and CC1 write the two params from the audio thread with `setValueNotifyingHost()`, the same call JUCE's own VST3 wrapper uses for host automation there; the bend is applied after the oscillator's scale snap, read once per modulation chunk; the wheels are dragged vertically by the distance moved, the pitch wheel returns to centre on release, and double-click resets either; the mod wheel drives nothing until plan 5.
- **Tests:** `OvertoneEnginePitchTests` gains a case for `bendSemitones()`; chapter 2 is not testable (drawing and drag feel, rule 2).

## Files to be touched

| File | Chapter | What changes |
|---|---|---|
| `src/Core/Parameters/ParameterConfigs.h` | 1 | Two IDs and ranges. |
| `src/Core/Parameters/ParameterRegistry.cpp` | 1 | Two params. |
| `src/Core/Parameters/DomainStateConfigs.h` | 1 | Two range entries. |
| `src/Generate/Overtone/OvertoneEngine.h` / `.cpp` | 1 | `bendSemitones()` and the per-chunk bend. |
| `src/PluginProcessor.h` / `.cpp` | 1 | Host pitch wheel and CC1 to the params. |
| `src/Tests/UnitTests/OvertoneEnginePitchTests.cpp` | 1 | New case. |
| `src/Keyboard/WheelConfig.h`, `WheelComponent.h` / `.cpp` | 2 | New. |
| `src/Keyboard/KeyboardStripConfig.h`, `KeyboardStripComponent.h` / `.cpp` | 2 | Wheel-section layout and children. |
| `src/Graphics/Configs/ConfigKeys.h`, `ConfigFactory.h` / `.cpp`, `ConfigRegistry.cpp` | 2 | `Wheel` family, colours, the range label style. |
| `src/PluginEditor.cpp` | 2 | Passes the parameter registry. |
| `src/Tests/UnitTests/ConfigFactoryTests.cpp` | 2 | `WheelConfig` round trip; `KeyboardStripConfig` rebuild. |
| `docs/structure.md`, `docs/human-documentation/src/…` | 1, 2 | New files and sections. |

## 1. The params, the ranges and the bend

### `ParameterConfigs.h`

After the tuning group:

```cpp
    /** The pitch wheel: −1 is full bend down, 1 full bend up; the ranges live in domain state. */
    static inline juce::String pitchBendID = "pitchBend";
    static inline float pitchBendMin = -1.0f;
    static inline float pitchBendMax = 1.0f;
    static inline float pitchBendStep = 0.0001f;
    static inline float pitchBendDefault = 0.0f;

    /** The mod wheel, 0..1; a modulation source rather than a target. */
    static inline juce::String modWheelID = "modWheel";
    static inline float modWheelMin = 0.0f;
    static inline float modWheelMax = 1.0f;
    static inline float modWheelStep = 0.0001f;
    static inline float modWheelDefault = 0.0f;
```

### `ParameterRegistry.cpp`

Appended at the end of `createParameterLayout()`, with the comment `// The keyboard strip's two wheels, Global because they belong to no one component.`: two `juce::AudioParameterFloat`s named "Pitch Bend" and "Mod Wheel", each from an explicit `NormalisableRange<float>(min, max, step)`, formatted with `ParameterFormats::normalised(selfRef, decimalsForStep(step))`, pushed with `ParameterScope::Global`.

### `DomainStateConfigs.h`

```cpp
    /** How many semitones a full upward pitch-wheel bend moves, 0..48. */
    static inline juce::String keyboardBendUpID = "keyboard_bend_up";

    /** How many semitones a full downward pitch-wheel bend moves, 0..48. */
    static inline juce::String keyboardBendDownID = "keyboard_bend_down";

    static constexpr int keyboardBendRangeMax = 48;
    static constexpr int keyboardBendRangeDefault = 12;
```

Declared after the keyboard's scale entries as `{ ParameterScope::Global, keyboardBendUpID, Kind::Int, 1, 1, 0.0f, (float) keyboardBendRangeMax, defaultBendRange }` and the same for down, with a local `const DefaultGenerator defaultBendRange = [](int, int) { return (float) keyboardBendRangeDefault; };`.

### `OvertoneEngine`

Public static, after `tunedSemitoneOffset()`:

```cpp
    /**
        The semitones a pitch-wheel position adds, scaling up and down separately.

        @param bend      the wheel, −1..1.
        @param upRange   semitones at bend 1.
        @param downRange semitones at bend −1, as a positive number.
    */
    [[nodiscard]] static double bendSemitones(float bend, int upRange, int downRange) noexcept;
```

Returns `bend >= 0 ? bend * upRange : bend * downRange`.

- Private members: `std::atomic<float>* pitchBendValue = nullptr;` (from `registry.getRawParameterPointer(ParameterConfigs::pitchBendID)` in the constructor), `DomainStateRegistry::Handle bendUpHandle, bendDownHandle;` (resolved in the constructor), and `double currentBendSemitones = 0.0;` with the comment `// Refreshed at each modulation chunk, so every voice retunes against one bend per chunk.`.
- In `processBlock()`, inside the `samplesUntilNextChunk <= 0` branch after `router.advanceChunk(...)`: `currentBendSemitones = bendSemitones(pitchBendValue->load(), roundToInt(domainState.get(bendUpHandle, 0)), roundToInt(domainState.get(bendDownHandle, 0)));`.
- `computeTunedFrequency()` adds `currentBendSemitones` to `totalSemitones` before the `std::pow`, with the comment `// After the snap, so a bend slides between scale notes rather than being pulled back onto them.`.

### `PluginProcessor`

- Private members `juce::RangedAudioParameter* pitchBendParameter = nullptr;` and `juce::RangedAudioParameter* modWheelParameter = nullptr;`, looked up through `registry.getAudioProcessorValueTreeState().getParameter()` in the constructor.
- Private method:

```cpp
    /** Writes the block's last host pitch-wheel and CC1 values into the two wheel params, so a hardware wheel moves the on-screen one. */
    void applyHostWheels(const juce::MidiBuffer& midi);
```

- It keeps the last pitch-wheel value (`(value - 8192) / (value >= 8192 ? 8191.0f : 8192.0f)`) and the last CC1 value (`value / 127.0f`) found in `midi`, and calls `setValueNotifyingHost(parameter->convertTo0to1(v))` on each that was found.
- `processBlock()` calls it after `keyboardInput.processBlock(...)` and before the engine.

### Checkboxes

- [x] Add to `OvertoneEnginePitchTests` first, "the bend scales up and down separately": `bendSemitones(1, 12, 7)` is 12, `bendSemitones(-1, 12, 7)` is −7, `bendSemitones(0.5f, 12, 7)` is 6, `bendSemitones(0, 12, 7)` is 0.
- [x] Add the params, the entries, the engine bend and the processor's host wheels.
- [x] Add a resolve check per new entry to `DomainStateRegistryTests`' "every ID the shipping layout declares resolves" case and raise its count by 2.
- [x] Run the unit suite until green.
- [x] Append to `docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md` "## Why the bend comes after the snap" — "A bend has to slide between scale notes, which it cannot do if the snap pulls it back onto them."
- [x] Commit `feat(keyboard): pitch-bend and mod-wheel params, and the engine's bend`.

## 2. The wheels on screen

### `ConfigKeys.h`

- New enum `WheelType { KeyboardWheel, // Both wheels on the keyboard strip };` after `KeyboardStripType`.
- `StateColorType` gains `KeyboardWheel_Track` ("A wheel's slot"), `KeyboardWheel_Thumb` ("A wheel's thumb; Hover and Select while dragged"), `KeyboardWheel_Outline` ("A wheel's slot outline"), `BendRangeTextLabelDraggable_Background`, `BendRangeTextLabelDraggable_Outline`, `BendRangeTextLabelDraggable_ValueDisplay` (each "The bend range labels' …" fill / outline / value text).
- `TextLabelDraggableType` gains `BendRangeTextLabelDraggable` ("The pitch wheel's up and down range").
- `EdgeType` gains `BendRangeTextLabelDraggable_Margin`.

### `src/Keyboard/WheelConfig.h`

Same shape as `KeyboardStripConfig`:

```cpp
/** Style for a WheelComponent: its slot, thumb and outline colours and the thumb's size. */
class WheelConfig
{
public:
    /**
        @param trackKey     Key for the slot the thumb travels in.
        @param thumbKey     Key for the thumb; Hover on hover, Select while dragged.
        @param outlineKey   Key for the slot's outline.
        @param thumbHeight  The thumb's height in pixels.
        @param outlineWidth The slot outline's width.
        @param cornerRadius The slot's and thumb's corner radius.
    */
    WheelConfig(ConfigKeys::StateColorType trackKey, ConfigKeys::StateColorType thumbKey,
                ConfigKeys::StateColorType outlineKey, int thumbHeight, float outlineWidth, float cornerRadius);

    // getTrackKey(), getThumbKey(), getOutlineKey(), getThumbHeight(), getOutlineWidth(), getCornerRadius().

    bool operator==(const WheelConfig&) const = default;

    [[nodiscard]] static const FieldTable<WheelConfig>& describeFields();

private:
    ConfigKeys::StateColorType trackKey;
    ConfigKeys::StateColorType thumbKey;
    ConfigKeys::StateColorType outlineKey;
    int thumbHeight;
    float outlineWidth;
    float cornerRadius;
};
```

Factory: `getWheelConfig(ConfigKeys::WheelType)` / `setWheelConfig(...)`, `std::map<ConfigKeys::WheelType, WheelConfig> wheelConfigs;`, registry `addFamily("Wheel", ...)` after `WaveformMeasuredView`; colours `KeyboardWheel_Track` → `Background_1`, `KeyboardWheel_Thumb` → `Foreground_3` with `{ {Hover, ColorManager::Text_main}, {Select, ColorManager::Selected} }`, `KeyboardWheel_Outline` → `Foreground_2`; entry `WheelConfig(KeyboardWheel_Track, KeyboardWheel_Thumb, KeyboardWheel_Outline, 10, 1.0f, 3.0f)`. The bend range label copies the `LfoTextLabelDraggable` colours, margin `EdgeConfig(2)` and `TextLabelDraggableConfig` arguments under its own keys.

### `src/Keyboard/WheelComponent.h`

```cpp
/**
    A vertical performance wheel bound to one parameter: dragged by the distance moved, reset by double-click.

    A spring-back wheel returns to its default when released, the way a hardware pitch wheel does; the
    other stays where it is left. Polls the parameter so host automation and a hardware wheel move it.
*/
class WheelComponent  : public BaseComponent,
                        private juce::Timer
{
public:
    /** `parameter` must outlive this; `springsBack` makes a release return the wheel to its default. */
    WheelComponent(ConfigKeys::WheelType key, EditableParameter& parameter, bool springsBack);

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void mouseDoubleClick(const juce::MouseEvent& event) override;

    /** How often the parameter is re-read. */
    static constexpr int pollIntervalMs = 33;

private:
    void timerCallback() override;

    const WheelConfig& config;
    EditableParameter& parameter;
    const bool springsBack;

    // The normalised value when the drag started, and the value last drawn.
    float dragStartValue = 0.0f;
    float shownValue = 0.0f;
    bool dragging = false;
};
```

- The thumb's centre runs from the slot's bottom (normalised 0) to its top (1), inset by half the thumb height.
- `mouseDown()`: `beginChangeGesture()`, store `dragStartValue = parameter.getValue()`, `dragging = true`.
- `mouseDrag()`: `setValueNotifyingHost(jlimit(0, 1, dragStartValue - event.getDistanceFromDragStartY() / travel))`, where `travel` is the slot height minus the thumb height.
- `mouseUp()`: a spring-back wheel sets `parameter.getDefaultValue()`; then `endChangeGesture()`, `dragging = false`.
- `mouseDoubleClick()`: a begin / set default / end gesture.
- `timerCallback()` repaints when `parameter.getValue()` differs from `shownValue`.

### `KeyboardStripConfig`

Gains, after `scaleSectionWidth`: `ConfigKeys::WheelType wheelKey`, `ConfigKeys::TextLabelDraggableType rangeLabelKey`, `int wheelWidth`, `int wheelGap`, `int rangeLabelWidth`, `int rangeLabelHeight`, each with a `@param`, a getter, a `describeFields()` entry (the four ints `nonNegative()`) and a member. The factory entry passes `KeyboardWheel, BendRangeTextLabelDraggable, 20, 6, 30, 22`.

### `KeyboardStripComponent`

- The constructor gains `ParameterRegistry& registry` after `input`; the editor passes `p.getParameterRegistry()`.
- Members:

```cpp
    std::unique_ptr<ApvtsEditableParameter> pitchBendEditable;
    std::unique_ptr<ApvtsEditableParameter> modWheelEditable;
    std::unique_ptr<DomainStateEditableParameter> bendUpEditable;
    std::unique_ptr<DomainStateEditableParameter> bendDownEditable;
    std::unique_ptr<WheelComponent> pitchWheel;
    std::unique_ptr<WheelComponent> modWheel;
    std::unique_ptr<TextLabelDraggableComponent> bendUpLabel;
    std::unique_ptr<TextLabelDraggableComponent> bendDownLabel;
```

- The two `ApvtsEditableParameter`s wrap `*registry.getAudioProcessorValueTreeState().getParameter(...)`; the two `DomainStateEditableParameter`s are `(domainState, watcher, handle, 0, "Bend Up" / "Bend Down", ParameterFormats::Unit::Semitones, 0)`; the pitch wheel springs back and the mod wheel does not.
- `resized()` lays out `wheelSection` left to right: a `rangeLabelWidth` column holding `bendUpLabel` at its top and `bendDownLabel` at its bottom, each `rangeLabelHeight` tall; `wheelGap`; the pitch wheel, `wheelWidth` wide and the section's full height; `wheelGap`; the mod wheel the same.

### Checkboxes

- [x] Add a "WheelConfig" round trip to `ConfigFactoryTests` flipping `thumbHeight`, and update the `KeyboardStripConfig` rebuild for the six new fields, first.
- [x] Add the keys, colours, `WheelConfig`, its family, entries and the bend range label style.
- [x] Add `WheelComponent` and the strip's wheel section.
- [x] Run the unit suite until green.
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; both clean.
- [x] Add the new files to `docs/structure.md`; write `docs/human-documentation/src/Keyboard/WheelComponent.md` with "## Why only the pitch wheel springs back" — "That is how hardware wheels behave, which is what a player expects."; and `WheelConfig.md` with one line naming what it styles.
- [x] Commit `feat(keyboard): pitch and mod wheels with the bend ranges`.
- [x] Tick this plan's boxes, set Status to finished, remove the ⛔ banner from plan 5 and mark it active.
