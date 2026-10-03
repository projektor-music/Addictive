# Round 3 — Keys fill the strip, scale menus open upward, a scale caption

Three keyboard-strip layout changes from the 2026-10-03 testing notes.

## Status

- Last completed: chapter 3 (the plan is finished).
- Next: round-4, `2026-10-03_round-4-qwerty-toggle.md`.
- Drift: none known.

## Decisions

- The keys start at **C-1** (MIDI 12) instead of C0, the developer's change for more notes.
- At 18px the keys still clip at the right; once C-1…G8 (68 white keys) no longer fills the width, every key widens evenly so the strip is always full, because the developer wants it full even at maximum width.
- Black keys widen in the same proportion as white keys.
- Opening upward is a `MenuDropdownConfig` flag, so the keyboard gets its own dropdown key and the oscillator's scale menus are unchanged.
- An upward submenu aligns its bottom with its folder row's bottom.
- The caption reads "Keyboard Highlight" (Title Case convention) and takes the top third of the scale section.

## Files to be touched

| File | Change |
|---|---|
| `src/Keyboard/PianoKeysComponent.h` / `.cpp` | Stretched key widths |
| `src/Graphics/Configs/Components/MenuDropdownConfig.h` | `opensUpward` |
| `src/Graphics/Components/Interactive/MenuListComponent.cpp` | Upward layout and submenus |
| `src/Graphics/Components/Interactive/MenuDropdownComponent.cpp` | Upward list area |
| `src/Graphics/Configs/ConfigKeys.h`, `ConfigFactory.cpp` | `KeyboardScaleMenuDropdown`, lowest note, caption key |
| `src/Keyboard/KeyboardStripConfig.h` | `scaleCaptionKey` |
| `src/Keyboard/KeyboardScaleComponent.h` / `.cpp` | The caption |
| `src/Keyboard/KeyboardStripComponent.cpp` | Passes the caption key |
| `src/Tests/UnitTests/ConfigFactoryTests.cpp` | Round-trip rebuild gains the caption key |
| `docs/plugin-vision.md`, `docs/human-documentation/` | Keys range |

## 1. Keys fill the strip

- [x] Add to `PianoKeysComponent.h`, public:

```cpp
    /** Settles the key widths for the new bounds. */
    void resized() override;

    /** How many white keys lie from `lowestNote` up to MIDI 127. */
    [[nodiscard]] static int whiteKeyCount(int lowestNote) noexcept;
```

- [x] Add to its private members:

```cpp
    // The widths resized() settled on: the config's, or wider so every key up to MIDI 127 fills the bounds.
    float whiteWidth = 0.0f;
    float blackWidth = 0.0f;
```

- [x] Implement `resized()`: `whiteWidth = juce::jmax((float) config.getWhiteKeyWidth(), (float) getWidth() / (float) whiteKeyCount(config.getLowestNote()))` and `blackWidth = (float) config.getBlackKeyWidth() * whiteWidth / (float) config.getWhiteKeyWidth()`.
- [x] In `keyBounds()`, use the two members instead of reading the config's widths.
- [x] In `ConfigFactory.cpp`'s `KeyboardStrip` entry change the lowest note `24` to `12`, and its comment to "18px keys from C-1 (MIDI 12, middle C being C3), widening once the whole range fits".
- [x] Update `docs/plugin-vision.md` §4.7's Keys bullet: range starts at C-1, clips at the right at 18px, and widens evenly once C-1…G8 fits so the strip is always full.
- [x] Not testable (rule 2); commit `feat(keyboard): keys start at C-1 and widen to fill the strip`; tick; update Status.

## 2. Scale menus open upward

- [x] Append to `MenuDropdownConfig`'s constructor a last parameter `bool opensUpward = false` (doc: `@param opensUpward Whether the list opens above the trigger instead of below it, for a trigger near the window's bottom edge.`), a field `bool opensUpward;`, a getter `[[nodiscard]] bool isOpeningUpward() const { return opensUpward; }`, and `Fields::member("opensUpward", &MenuDropdownConfig::opensUpward)` in `describeFields()`, and pass `original.isOpeningUpward()` last in `ConfigFactoryTests.cpp`'s `MenuDropdownConfig` round-trip rebuild.
- [x] In `MenuListComponent::layOutColumns()`, record `const int bottomBefore = area.getBottom();`, take `availableHeight` as `bottomBefore - inset * 2` (floored at `rowHeight`) when `dropdownConfig.isOpeningUpward()`, and after `area.setSize(...)` re-pin with `area.setY(bottomBefore - area.getHeight())` in that case.
- [x] In `MenuDropdownComponent::listAreaInLocalSpace()`, return `{ border.getX(), border.getY() - height, border.getWidth(), height }` when the config opens upward, where `height` is `list->getPreferredHeight()`.
- [x] In `MenuListComponent::openSubmenu()`, build `area` with its top at `rowTopInTop.getY() + folderRow.getHeight() - height` when opening upward, so `layOutColumns()` pins its bottom to the folder row's bottom.
- [x] Add `KeyboardScaleMenuDropdown, // The keyboard strip's key and scale dropdowns, which open upward` to `ConfigKeys::MenuDropdownType`, and a factory entry identical to `MusicalScaleMenuDropdown`'s with `juce::Justification::centredLeft, true` appended.
- [x] Change the `KeyboardStrip` factory entry's scale menu key from `MusicalScaleMenuDropdown` to `KeyboardScaleMenuDropdown`.
- [x] Not testable (rule 2); commit `feat(menus): a dropdown can open upward, and the keyboard's scale menus do`; tick; update Status.

## 3. The "Keyboard Highlight" caption

- [x] Add a constructor parameter `ConfigKeys::TextLabelStaticType scaleCaptionKey` to `KeyboardStripConfig` after `voiceSectionKey` (doc: `@param scaleCaptionKey Key for the caption above the scale section's two dropdowns.`), with its field, getter `getScaleCaptionKey()` and `describeFields()` row.
- [x] Pass `VoiceTextLabelStatic` for it in the `KeyboardStrip` factory entry.
- [x] Give `KeyboardScaleComponent`'s constructor a second parameter `ConfigKeys::TextLabelStaticType captionKey`, a member `std::unique_ptr<TextLabelStaticComponent> caption;` built with the text `"Keyboard Highlight"`, and include `Graphics/Components/General/TextLabelStaticComponent.h`.
- [x] Rewrite `KeyboardScaleComponent::resized()` as three equal rows, top to bottom caption, key menu, scale menu, and update its header line to say so.
- [x] Pass `config.getScaleCaptionKey()` from `KeyboardStripComponent`'s constructor.
- [x] Pass `original.getScaleCaptionKey()` in `ConfigFactoryTests.cpp`'s `KeyboardStripConfig` round-trip rebuild, and run the unit tests.
- [x] Not testable (rule 2); commit `feat(keyboard): caption the scale section "Keyboard Highlight"`; tick; update Status.
- [x] Update every `docs/human-documentation/` file mirroring a source file this plan changed.
