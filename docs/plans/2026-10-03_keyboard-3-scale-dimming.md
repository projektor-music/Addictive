# Keyboard strip 3 of 6 — scale section and dimming

The strip's scale section picks the keyboard's own key, scale and mode, and keys outside it are dimmed.

## Status

- **Finished.** Plan 4 is now active; plans 5–6 open with a ⛔ banner.
- **Last completed:** chapter 2.
- **Next:** nothing; plan 4.
- **Drift:** `DomainStateRegistryTests` counts every domain-state entry, so chapter 1 also updated it; plans 4–6 now carry the same step.
- **Decisions already taken, so nothing below is open:** a dedicated `KeyboardScaleComponent` rather than `MusicalScaleComponent`, because it should take a little less width; two dropdowns stacked in two rows with no descriptor labels — Key on top, Scale (with its nested modes) below — reusing `MusicalScaleComponent::buildKeyNodes()`, `buildScaleNodes()` and `scaleLeafId()` and the `MusicalScaleMenuDropdown` style; a choice applies instantly; dimming is visual only and every key still plays; "Off" (the default) dims nothing; a pressed key shows its pressed colour whether or not it is dimmed; the three entries are `ParameterScope::Global` domain state so a §8 broadcast can reach them when it is built.
- **Tests:** chapter 1 is not testable beyond what `InitPresetTests`' exhaustiveness case already covers for new entries; chapter 2 is layout and colour (rule 2).

## Files to be touched

| File | Chapter | What changes |
|---|---|---|
| `src/Core/Parameters/DomainStateConfigs.h` | 1 | Three entries. |
| `src/Keyboard/KeyboardScaleComponent.h` / `.cpp` | 1 | New. |
| `src/Keyboard/KeyboardStripConfig.h` | 1, 2 | `scaleMenuKey`; two dimmed colour keys. |
| `src/Keyboard/KeyboardStripComponent.h` / `.cpp` | 1, 2 | Hosts the scale section; feeds the choice to the keys. |
| `src/Keyboard/PianoKeysComponent.h` / `.cpp` | 2 | Draws dimmed keys. |
| `src/Graphics/Configs/ConfigKeys.h`, `ConfigFactory.cpp` | 2 | Dimmed colours. |
| `src/PluginEditor.cpp` | 1 | Passes the domain-state registry and watcher. |
| `src/Tests/UnitTests/ConfigFactoryTests.cpp` | 1, 2 | `KeyboardStripConfig` rebuild. |
| `docs/structure.md`, `docs/human-documentation/src/Keyboard/…` | 1, 2 | New file and sections. |

## 1. The scale section

### `DomainStateConfigs.h`

After the oscillator's scale IDs:

```cpp
    /** The keyboard strip's own key, 0..11; dims keys only and never changes what a key plays. */
    static inline juce::String keyboardScaleKeyID = "keyboard_scale_key";

    /** The keyboard strip's MusicalScale::Scale; Off dims nothing. */
    static inline juce::String keyboardScaleTypeID = "keyboard_scale_type";

    /** The keyboard strip's rotation within its scale. */
    static inline juce::String keyboardScaleModeID = "keyboard_scale_mode";
```

Declared after the oscillator's three, each with the same kind, range and generator as its `oscScale…` counterpart but `ParameterScope::Global`.

### `KeyboardStripConfig`

Gains `ConfigKeys::MenuDropdownType scaleMenuKey` after `keyOutlineKey` — constructor parameter (`@param scaleMenuKey Key for the scale section's two dropdowns.`), getter `getScaleMenuKey()`, `describeFields()` entry and member, all in that position. The factory entry passes `MusicalScaleMenuDropdown`.

### `src/Keyboard/KeyboardScaleComponent.h`

```cpp
/**
    The keyboard strip's scale section: a Key dropdown over a Scale dropdown whose multi-rotation scales open their modes.

    Writes the keyboard's own three entries the moment a choice is made, and follows them when anything
    else writes them. Narrower than MusicalScaleComponent because it carries no labels and no snap toggles.
*/
class KeyboardScaleComponent  : public BaseComponent
{
public:
    /** `domainState` and `watcher` must outlive this. */
    KeyboardScaleComponent(ConfigKeys::MenuDropdownType menuKey, DomainStateRegistry& domainState,
                           DomainStateWatcher& watcher);

    /** Drops this component's watches. */
    ~KeyboardScaleComponent() override;

    /** Key on the top half, Scale on the bottom half. */
    void resized() override;

    /** The choice the three entries currently hold, with the mode wrapped into the scale's rotations. */
    [[nodiscard]] MusicalScale::Choice getChoice() const;

    /** Fired after the choice changes, from either a menu or a watch. */
    std::function<void()> onChoiceChanged;

private:
    /** Pushes both menus back to the entries; writes nothing, so it cannot loop. */
    void refreshFromState();

    /** Writes the scale and mode a "<scale>:<mode>" leaf id names; a malformed id writes nothing. */
    void applyScaleSelection(const juce::String& id);

    DomainStateRegistry& domainState;
    DomainStateWatcher& watcher;

    DomainStateRegistry::Handle keyHandle;
    DomainStateRegistry::Handle scaleHandle;
    DomainStateRegistry::Handle modeHandle;

    std::unique_ptr<MenuDropdownComponent> keyMenu;
    std::unique_ptr<MenuDropdownComponent> scaleMenu;

    // The key the scale menu's mode names were built for, so the tree is rebuilt only when it moves.
    int labelledKey = -1;
};
```

- Built like `MusicalScaleComponent`'s constructor and `refreshFromState()`, minus the labels and toggles; the watches use the same `watchDivisor` value that file uses.
- `refreshFromState()` ends by calling `onChoiceChanged` when it is set.
- `keyMenu->onSelect` writes the key; `scaleMenu->onSelect` calls `applyScaleSelection()`; both then call `onChoiceChanged`.

### `KeyboardStripComponent`

- The constructor becomes `KeyboardStripComponent(ConfigKeys::KeyboardStripType key, KeyboardInput& input, DomainStateRegistry& domainState, DomainStateWatcher& watcher);` with both new references documented "must outlive this".
- A member `std::unique_ptr<KeyboardScaleComponent> scale;` built from `config.getScaleMenuKey()`, laid into `scaleSection` in `resized()`.
- `PluginEditor.cpp` passes `p.getDomainStateRegistry(), domainStateWatcher`.

### Checkboxes

- [x] Update `ConfigFactoryTests`' `KeyboardStripConfig` rebuild for `scaleMenuKey` first.
- [x] Add the three entries.
- [x] Add `KeyboardScaleComponent` and host it in the strip.
- [x] Run the unit suite until green.
- [x] Add the file to `docs/structure.md` and write `docs/human-documentation/src/Keyboard/KeyboardScaleComponent.md` with "## Why not the oscillator's scale unit" — "The developer wanted a dedicated component that takes a little less width; the menu trees are shared so the two cannot disagree."
- [x] Commit `feat(keyboard): the strip's own key and scale`.

## 2. Dimming

### Keys and colours

- `StateColorType` gains `PianoKey_WhiteDimmed` ("A white key outside the keyboard's scale") and `PianoKey_BlackDimmed` ("A black key outside the keyboard's scale"), beside `PianoKey_Outline`.
- `ConfigFactory.cpp`: `StateColorConfig(ColorManager::Foreground_3)` and `StateColorConfig(ColorManager::Background_3)`.
- `KeyboardStripConfig` gains `dimmedWhiteKeyKey` and `dimmedBlackKeyKey` after `blackKeyKey`, in the constructor (`@param dimmedWhiteKeyKey Key for a white key outside the scale.` / `@param dimmedBlackKeyKey Key for a black key outside the scale.`), getters, `describeFields()` and members.

### `PianoKeysComponent`

Public addition:

```cpp
    /** The scale keys are dimmed against; Off dims nothing. Repaints. */
    void setScaleChoice(MusicalScale::Choice choice);
```

Private member `MusicalScale::Choice scaleChoice;`. In `paint()`, a key that is not lit and fails `MusicalScale::contains(note, scaleChoice)` fills with its dimmed colour.

### `KeyboardStripComponent`

The constructor sets `scale->onChoiceChanged = [this] { keys->setScaleChoice(scale->getChoice()); };` and seeds it once with the same call.

### Checkboxes

- [x] Update `ConfigFactoryTests`' rebuild for the two dimmed keys first.
- [x] Add the colours, the config fields, `setScaleChoice()` and the strip's wiring.
- [x] Run the unit suite until green.
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; both clean.
- [x] Append to `docs/human-documentation/src/Keyboard/PianoKeysComponent.md` "## Why dimming never blocks a key" — "The developer chose dimming as a visual guide only, so a dimmed key that stays silent never reads as broken."
- [x] Commit `feat(keyboard): dim keys outside the keyboard's scale`.
- [x] Tick this plan's boxes, set Status to finished, remove the ⛔ banner from plan 4 and mark it active.
