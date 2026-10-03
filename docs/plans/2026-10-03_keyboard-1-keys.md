# Keyboard strip 1 of 6 — the playable keys

The set runs **1 keys** → 2 QWERTY input → 3 scale dimming → 4 wheels → 5 mod wheel card → 6 voices and glide.

The strip gets its 80px, its three fixed side sections (empty until later plans), and keys you can play with the mouse.

## Status

- **Finished.** Plan 2 is now active; plans 3–6 open with a ⛔ banner.
- **Last completed:** chapter 2.
- **Next:** nothing; plan 2.
- **Drift:** the strip is built before the editor's `setSize()`, which fires `resized()`; the plan now says so.
- **Decisions already taken, so nothing below is open:** everything in `docs/plugin-vision.md` §4.7's 2026-10-03 block; on-screen notes reach the engine through a `juce::MidiMessageCollector` and every sounding note is tracked by a `juce::MidiKeyboardState`, both owned by a new `KeyboardInput` in the processor; the keys are drawn by our own component, not `juce::MidiKeyboardComponent`, so they follow the config and skin system; dragging outside every key keeps the held note; the side-section widths are authored now at their final values (90 / 220 / 120) so later plans never move the keys.
- **Tests:** one new class, `KeyboardInputTests` (cap raised to 51 for it on 2026-10-03, rule 1's state-machine category); chapter 2 is not testable (layout and drawing, rule 2).

## Files to be touched

| File | Chapter | What changes |
|---|---|---|
| `src/Keyboard/KeyboardInput.h` / `.cpp` | 1 | New. |
| `src/Tests/UnitTests/KeyboardInputTests.cpp` | 1 | New. |
| `src/PluginProcessor.h` / `.cpp` | 1 | Owns `KeyboardInput`, prepares and feeds it. |
| `src/Keyboard/KeyboardStripConfig.h` | 2 | New. |
| `src/Keyboard/KeyboardStripComponent.h` / `.cpp` | 2 | New. |
| `src/Keyboard/PianoKeysComponent.h` / `.cpp` | 2 | New. |
| `src/Graphics/Configs/ConfigKeys.h` | 2 | `KeyboardStripType`, colour and edge keys. |
| `src/Graphics/Configs/ConfigFactory.h` / `.cpp` | 2 | `KeyboardStripConfig` family and entries. |
| `src/Graphics/Configs/ConfigRegistry.cpp` | 2 | `addFamily("KeyboardStrip", …)`. |
| `src/Tests/UnitTests/ConfigFactoryTests.cpp` | 2 | `KeyboardStripConfig` round trip. |
| `src/Core/Util/Constants.h` | 2 | `keyboardStripHeight` 60 → 80 and its comment. |
| `src/PluginEditor.h` / `.cpp` | 2 | Owns and lays out the strip. |
| `docs/structure.md`, `docs/human-documentation/src/Keyboard/…` | 1, 2 | New folder and files. |

## 1. `KeyboardInput`

The processor-side bridge: the UI queues notes and aftertouch, the audio thread merges them into the block, and every sounding note from any source is tracked for lit keys.

### `src/Keyboard/KeyboardInput.h`

```cpp
#pragma once

#include <JuceHeader.h>

/**
    Merges the keyboard strip's notes into the processor's MIDI and tracks every sounding note.

    The message thread queues note-ons, note-offs and polyphonic aftertouch; processBlock() appends them
    to the host's buffer and then records every note in that buffer, so isNoteOn() answers for the
    strip, the computer keyboard and the host alike.

    Threading: prepare() on whatever thread calls prepareToPlay(); noteOn(), noteOff(), aftertouch() and
    releaseAll() on the message thread; processBlock() on the audio thread; isNoteOn() on any thread.
*/
class KeyboardInput
{
public:
    /** The channel every message this class creates is sent on. */
    static constexpr int midiChannel = 1;

    /** Stores the sample rate the queued messages are timed against; must run before processBlock(). */
    void prepare(double sampleRate);

    /** Queues a note-on; `velocity` is 0..1 and is raised to 1/127 so a note-on is never a note-off. */
    void noteOn(int note, float velocity);

    /** Queues a note-off for `note`. */
    void noteOff(int note);

    /** Queues polyphonic aftertouch for `note`; `pressure` is 0..1. */
    void aftertouch(int note, float pressure);

    /** Queues a note-off for every note this class queued a note-on for and has not released. */
    void releaseAll();

    /** Appends the queued messages to `midi`, then records every note-on and note-off in it. */
    void processBlock(juce::MidiBuffer& midi, int numSamples);

    /** Whether `note` is sounding on any channel, from any source. */
    [[nodiscard]] bool isNoteOn(int note) const;

private:
    /** Queues `message` stamped with the current time. */
    void queue(juce::MidiMessage message);

    juce::MidiMessageCollector collector;
    juce::MidiKeyboardState state;

    // Notes this class started and has not released, so releaseAll() touches only its own. Message thread only.
    std::bitset<128> started;
};
```

- `prepare()` calls `collector.reset(sampleRate)`.
- `queue()` sets `message.setTimeStamp(juce::Time::getMillisecondCounterHiRes() * 0.001)` and calls `collector.addMessageToQueue(message)`.
- `noteOn()` ignores a note outside 0..127, queues `juce::MidiMessage::noteOn(midiChannel, note, juce::jmax(1.0f / 127.0f, velocity))` and sets `started[note]`.
- `noteOff()` ignores a note outside 0..127, queues `juce::MidiMessage::noteOff(midiChannel, note)` and clears `started[note]`.
- `aftertouch()` queues `juce::MidiMessage::aftertouchChange(midiChannel, note, juce::jlimit(0, 127, juce::roundToInt(pressure * 127.0f)))`.
- `releaseAll()` calls `noteOff()` for every set bit.
- `processBlock()` calls `collector.removeNextBlockOfMessages(midi, numSamples)` when `numSamples > 0`, then `state.processNextMidiBuffer(midi, 0, numSamples, false)`.
- `isNoteOn()` returns `state.isNoteOnForChannels(0xffff, note)`, false outside 0..127.

### `PluginProcessor`

- Include `"Keyboard/KeyboardInput.h"`; a private member `KeyboardInput keyboardInput;` declared after `overtoneEngine`, with the comment `// Queued from the keyboard strip on the message thread and merged into each block before the engine reads it.`
- Public accessor after `getLfoOscillator()`:

```cpp
    /** The on-screen and computer-keyboard note input, for the keyboard strip. Valid for as long as this processor is. */
    [[nodiscard]] KeyboardInput& getKeyboardInput() noexcept;
```

- `prepareToPlay()` calls `keyboardInput.prepare(sampleRate);`.
- `processBlock()` calls `keyboardInput.processBlock(midiMessages, buffer.getNumSamples());` immediately before `overtoneEngine.processBlock(buffer, midiMessages);`, with the comment `// Before the engine, so a key pressed on screen sounds in this block.`

### Checkboxes

- [x] Write `KeyboardInputTests.cpp` first (category `"Core"`): "a queued note reaches the block" — after `prepare(44100.0)` and `noteOn(60, 0.5f)`, `processBlock()` on an empty 512-sample buffer leaves exactly one note-on for 60 on channel 1 with velocity 64 (rounding of 0.5 × 127); "a host note lights its key" — a buffer holding a note-on for 48 on channel 5 makes `isNoteOn(48)` true, and a following note-off makes it false; "velocity zero still sounds" — `noteOn(60, 0.0f)` produces a note-on with velocity 1; "releaseAll releases only its own notes" — after `noteOn(60, 1.0f)`, a host note-on for 62 and `releaseAll()`, the next block holds a note-off for 60 and none for 62.
- [x] Implement `KeyboardInput`.
- [x] Wire it into `PluginProcessor`.
- [x] Run the unit suite until green.
- [x] Add `src/Keyboard/` and both files to `docs/structure.md`, and write `docs/human-documentation/src/Keyboard/KeyboardInput.md` with "## Why a collector and a keyboard state" — "The collector carries the strip's own messages including aftertouch, which `MidiKeyboardState` cannot queue, and the state tracks every source so the keys can light for host notes too."
- [x] Commit `feat(keyboard): merge on-screen notes into the processor's MIDI`.

## 2. The strip and the keys

The strip takes 80px off the tab area and lays out a fixed wheel section, the keys, and fixed voice and scale sections.

### `ConfigKeys.h`

- New enum after `ConsoleType`:

```cpp
    enum KeyboardStripType
    {
        KeyboardStrip,                  // The performance strip along the editor's bottom edge
    };
```

- `StateColorType` gains, in a `KeyboardStrip_` / `PianoKey_` group beside the other strip-level colours:
  - `KeyboardStrip_Background` — "The keyboard strip's fill behind every section"
  - `KeyboardStrip_Outline` — "The keyboard strip's top edge and the lines between its sections"
  - `PianoKey_White` — "A white key's fill; Select is the pressed colour"
  - `PianoKey_Black` — "A black key's fill; Select is the pressed colour"
  - `PianoKey_Outline` — "The line between two keys"
- `EdgeType` gains `KeyboardStrip_Padding` — "Inset between the keyboard strip's edge and its sections".

### `src/Keyboard/KeyboardStripConfig.h`

Same shape as `Console/ConsoleConfig.h`: constructor, getters, defaulted `operator==`, `describeFields()` in member order, private members in this order.

```cpp
/** Style and layout data for a KeyboardStripComponent: its colours, the keys' geometry and the three fixed section widths. */
class KeyboardStripConfig
{
public:
    /**
        @param backgroundKey      Key for the fill behind every section.
        @param outlineKey         Key for the top edge and the section dividers.
        @param whiteKeyKey        Key for a white key; its Select colour is the pressed colour.
        @param blackKeyKey        Key for a black key; its Select colour is the pressed colour.
        @param keyOutlineKey      Key for the line between two keys.
        @param whiteKeyWidth      Width of every white key in pixels; the keys never stretch.
        @param blackKeyWidth      Width of every black key in pixels.
        @param blackKeyHeightRatio A black key's height as a fraction of the keys' height.
        @param lowestNote         The MIDI note of the leftmost key.
        @param wheelSectionWidth  Fixed width of the wheel section on the left.
        @param voiceSectionWidth  Fixed width of the voice section, left of the scale section.
        @param scaleSectionWidth  Fixed width of the scale section on the right.
        @param paddingKey         Key for the inset between the strip's edge and its sections, or std::nullopt for none.
    */
    KeyboardStripConfig(ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType outlineKey,
                        ConfigKeys::StateColorType whiteKeyKey, ConfigKeys::StateColorType blackKeyKey,
                        ConfigKeys::StateColorType keyOutlineKey,
                        int whiteKeyWidth, int blackKeyWidth, float blackKeyHeightRatio, int lowestNote,
                        int wheelSectionWidth, int voiceSectionWidth, int scaleSectionWidth,
                        std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt);

    // One getter per field, named get<Field>() / get<Field>Key(), as in ConsoleConfig.

    bool operator==(const KeyboardStripConfig&) const = default;

    [[nodiscard]] static const FieldTable<KeyboardStripConfig>& describeFields();

private:
    ConfigKeys::StateColorType backgroundKey;
    ConfigKeys::StateColorType outlineKey;
    ConfigKeys::StateColorType whiteKeyKey;
    ConfigKeys::StateColorType blackKeyKey;
    ConfigKeys::StateColorType keyOutlineKey;
    int whiteKeyWidth;
    int blackKeyWidth;
    float blackKeyHeightRatio;
    int lowestNote;
    int wheelSectionWidth;
    int voiceSectionWidth;
    int scaleSectionWidth;
    std::optional<ConfigKeys::EdgeType> paddingKey;
};
```

`describeFields()` bounds: the five widths take `FieldBounds::nonNegative()`, `blackKeyHeightRatio` takes `{ 0.0, 1.0 }`, `lowestNote` takes `{ 0.0, 127.0 }`.

### `ConfigFactory`

- `#include "Keyboard/KeyboardStripConfig.h"`; `getKeyboardStripConfig(ConfigKeys::KeyboardStripType)` and `setKeyboardStripConfig(ConfigKeys::KeyboardStripType, const KeyboardStripConfig&)` beside the console pair, with the same doc lines; `std::map<ConfigKeys::KeyboardStripType, KeyboardStripConfig> keyboardStripConfigs;`.
- Colours, beside the console's:

```cpp
    stateColorConfigs.emplace(KeyboardStrip_Background, StateColorConfig(ColorManager::Background_2));
    stateColorConfigs.emplace(KeyboardStrip_Outline,    StateColorConfig(ColorManager::Foreground_2));
    stateColorConfigs.emplace(PianoKey_White,   StateColorConfig(ColorManager::Text_main, { {Select, ColorManager::Selected} }));
    stateColorConfigs.emplace(PianoKey_Black,   StateColorConfig(ColorManager::Background_1, { {Select, ColorManager::Selected} }));
    stateColorConfigs.emplace(PianoKey_Outline, StateColorConfig(ColorManager::Background_3));
```

- `edgeConfigs.emplace(KeyboardStrip_Padding, EdgeConfig(4));`
- The entry, with the comment `// 18px keys from C0 (MIDI 24, middle C being C3); the three side widths are final so later sections never move the keys.`:

```cpp
    keyboardStripConfigs.emplace(KeyboardStrip,
        KeyboardStripConfig(KeyboardStrip_Background, KeyboardStrip_Outline, PianoKey_White, PianoKey_Black,
                            PianoKey_Outline, 18, 11, 0.62f, 24, 90, 220, 120, KeyboardStrip_Padding));
```

- `ConfigRegistry.cpp` gains `addFamily("KeyboardStrip", &ConfigFactory::getKeyboardStripConfig, &ConfigFactory::setKeyboardStripConfig);` in alphabetical position (after `InsertSlot`).

### `src/Keyboard/PianoKeysComponent.h`

```cpp
/**
    The playable keys: drawn from the strip's config, played with the mouse, and lit for any sounding note.

    The leftmost key is the config's lowest note and keys continue rightward until the bounds run out;
    the last one is cut off at the right edge rather than squeezed. Velocity follows where a key is
    pressed, top soft to bottom 127; dragging down on a held key sends aftertouch, and dragging onto
    another key plays it instead.
*/
class PianoKeysComponent  : public BaseComponent,
                            private juce::Timer
{
public:
    /** `config` and `input` must outlive this. */
    PianoKeysComponent(const KeyboardStripConfig& config, KeyboardInput& input);

    /** Releases a note still held by the mouse. */
    ~PianoKeysComponent() override;

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;

    /** Whether `note` is a black key. */
    [[nodiscard]] static bool isBlackKey(int note) noexcept;

    /** The velocity, 1..127, of a press `y` pixels into a key spanning `keyTop` to `keyTop + keyHeight`. */
    [[nodiscard]] static int velocityFor(float y, float keyTop, float keyHeight) noexcept;

    /** How often lit keys are re-checked. */
    static constexpr int pollIntervalMs = 33;

private:
    void timerCallback() override;

    /** The note under `position`, black keys first, or std::nullopt when it is over no key. */
    [[nodiscard]] std::optional<int> noteAt(juce::Point<float> position) const;

    /** The rectangle of `note` in local coordinates; empty when the note is left of the lowest. */
    [[nodiscard]] juce::Rectangle<float> keyBounds(int note) const;

    /** The highest note whose key starts inside the bounds. */
    [[nodiscard]] int highestVisibleNote() const;

    /** Starts `note` with the velocity `position` gives it. */
    void press(int note, juce::Point<float> position);

    const KeyboardStripConfig& config;
    KeyboardInput& input;

    // The note the mouse holds, and where it was pressed, for aftertouch and glissando.
    std::optional<int> mouseNote;
    float pressY = 0.0f;
    int lastPressure = 0;

    // Which notes were lit at the last poll, so a repaint happens only on a change.
    std::bitset<128> lit;
};
```

- Geometry: a white key's index counts white keys from `lowestNote`; its x is `index * whiteKeyWidth`, full height. A black key is centred on the boundary after the white key below it: x = `(whiteIndexBelow + 1) * whiteKeyWidth - blackKeyWidth / 2`, height `blackKeyHeightRatio * getHeight()`.
- `velocityFor()` returns `juce::jlimit(1, 127, 1 + juce::roundToInt(126.0f * (y - keyTop) / keyHeight))`.
- `paint()`: white keys, then black keys, each filled with its key's base colour or its Select colour when `input.isNoteOn(note)`; a 1px `keyOutlineKey` line on each white key's right edge.
- `mouseDown()`: `noteAt()`; if found, `press()`, store `mouseNote`, `pressY = position.y`, `lastPressure = 0`.
- `mouseDrag()`: when `noteAt()` names another note, `input.noteOff(*mouseNote)` then `press()` the new one; when it names the same note, pressure = `jlimit(0, 127, roundToInt(127 * (y - pressY) / (keyBounds(note).getBottom() - pressY)))` and, when it differs from `lastPressure`, `input.aftertouch(note, pressure / 127.0f)`; over no key, nothing changes.
- `mouseUp()` and the destructor: `input.noteOff(*mouseNote)` when set, then reset it.
- The constructor calls `startTimer(pollIntervalMs)`; `timerCallback()` rebuilds a bitset from `input.isNoteOn()` for `lowestNote..highestVisibleNote()` and repaints when it differs from `lit`.

### `src/Keyboard/KeyboardStripComponent.h`

```cpp
/**
    The performance strip along the editor's bottom: a fixed wheel section, the keys taking the rest,
    and fixed voice and scale sections on the right. The side sections never scale with the window;
    only the keys' width changes.
*/
class KeyboardStripComponent  : public BaseComponent
{
public:
    /** Resolves `key`'s config; `input` must outlive this. */
    KeyboardStripComponent(ConfigKeys::KeyboardStripType key, KeyboardInput& input);

    void paint(juce::Graphics& g) override;

    /** Takes the wheel section off the left, then the scale and voice sections off the right; the keys get what is left. */
    void resized() override;

    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

private:
    const KeyboardStripConfig& config;

    std::unique_ptr<PianoKeysComponent> keys;

    // Each section's area from the last resized(), kept for paint()'s dividers and for the sections later plans fill.
    juce::Rectangle<int> wheelSection;
    juce::Rectangle<int> voiceSection;
    juce::Rectangle<int> scaleSection;
};
```

- `resized()`: from `getContentBounds()`, `wheelSection = removeFromLeft(wheelSectionWidth)`, `scaleSection = removeFromRight(scaleSectionWidth)`, `voiceSection = removeFromRight(voiceSectionWidth)`, and `keys->setBounds(` what remains `)`.
- `paint()`: fill the local bounds with `backgroundKey`'s base, a 1px `outlineKey` line along the top edge, and 1px vertical `outlineKey` lines at the right edge of `wheelSection` and the left edges of `voiceSection` and `scaleSection`.

### `Constants.h` and the editor

- `keyboardStripHeight` becomes `80`; its paragraph becomes: "keyboardStripHeight is the keyboard strip's own height; its 20px over the old reservation came out of the tab area, which is the remainder."
- `PluginEditor.h` includes `"Keyboard/KeyboardStripComponent.h"` and declares `std::unique_ptr<KeyboardStripComponent> keyboardStrip;` after `modulatorPanel`.
- The constructor builds it with `std::make_unique<KeyboardStripComponent>(ConfigKeys::KeyboardStrip, p.getKeyboardInput())` beside `modulatorRack`, before `setSize()` fires the first `resized()`, and `mainPanel->addAndMakeVisible`s it after `modulatorPanel`.
- `resized()`: `bounds.removeFromBottom(regions.keyboardStrip);` becomes `keyboardStrip->setBounds(bounds.removeFromBottom(regions.keyboardStrip));` and its "Reserved and then discarded" comment is deleted.

### Checkboxes

- [x] Update `ConfigFactoryTests` first: a "KeyboardStripConfig" case flipping `whiteKeyWidth` by one, built like the "ConsoleConfig" case.
- [x] Add the keys, `KeyboardStripConfig`, the factory family, its entries and the registry family.
- [x] Add `PianoKeysComponent` and `KeyboardStripComponent`.
- [x] Change `keyboardStripHeight` and wire the strip into the editor.
- [x] Run the unit suite until green.
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; both clean.
- [x] Add the three new files to `docs/structure.md`, and write the mirrored docs: `KeyboardStripComponent.md` with "## Why the side sections never scale" — "The developer wanted only the keys' section to change width, with keys disappearing behind the right-hand controls rather than shrinking."; `PianoKeysComponent.md` with "## Why the keys start at C0 and never stretch" — "Middle C is C3 as in Ableton, so C0 keeps the bass octaves in reach, and a fixed key width keeps the keys the same size to aim at."; `KeyboardStripConfig.md` with one line naming what it styles.
- [x] Commit `feat(keyboard): draw the strip and play its keys with the mouse`.
- [x] Tick this plan's boxes, set Status to finished, remove the ⛔ banner from plan 2 and mark it active.
