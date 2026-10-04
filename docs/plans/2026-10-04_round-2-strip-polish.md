# Round 2 — Keyboard strip polish and no corner grip

The second of two sequenced plans from the 2026-10-04 testing notes: a centred caption, even margins around the scale divider, a box around the keyboard toggle, and no corner grip.

## Status

- Finished 2026-10-04: all five chapters committed.
- Next: none; no active plan.
- Drift: none found.

## Decisions

- "Keyboard Highlight" is centred horizontally in the scale section.
- The scale menus sit 6px from the divider on their left, matching the 6px to the strip's right edge (strip padding 4 + menu margin 2).
- Legato, Scaled and Always / Overlap sit 6px from the same divider, so both sides of it match.
- The Keyboard caption and its toggle share an outlined box with a darker background, showing they are a separate control from the voice settings (the developer's reasoning).
- The bottom-right corner grip is removed: JUCE's standalone window makes its own frame resizable from `isResizable()` (`juce_StandaloneFilterWindow.h`), and a host resizes through its own window frame.

## Files to be touched

| File | Change |
|---|---|
| `src/Graphics/Configs/ConfigKeys.h` | `KeyboardHighlightTextLabelStatic`, `VoiceKeyboardBox_Background`, `VoiceKeyboardBox_Outline` |
| `src/Graphics/Configs/ConfigFactory.cpp` | The new entries, the `KeyboardStrip` and `VoiceSection` entries |
| `src/Keyboard/KeyboardStripConfig.h` | `sectionGap` |
| `src/Keyboard/KeyboardStripComponent.h` / `.cpp` | The scale and voice sections keep clear of the divider |
| `src/Keyboard/VoiceSectionConfig.h` | The keyboard box's keys and sizes |
| `src/Keyboard/VoiceSectionComponent.h` / `.cpp` | The keyboard box |
| `src/PluginEditor.cpp` | No corner grip |
| `src/Tests/UnitTests/ConfigFactoryTests.cpp` | Both round-trip rebuilds |
| `docs/plugin-vision.md` | §4.7's voice section bullet |
| `docs/human-documentation/src/` | `Keyboard/KeyboardStripComponent.md`, `KeyboardStripConfig.md`, `VoiceSectionComponent.md`, `VoiceSectionConfig.md`, `PluginEditor.md` |

## 1. Centred caption

- [x] Add to `ConfigKeys::TextLabelStaticType`, after `HarmonicGlobalsTextLabelStatic`:

```cpp
        KeyboardHighlightTextLabelStatic,       // The "Keyboard Highlight" caption, centred over the scale section
```

- [x] Add after the `VoiceTextLabelStatic` emplace in `ConfigFactory.cpp`:

```cpp
    // Shares the voice captions' text and margin keys, since both sit in the one strip.
    textLabelStaticConfigs.emplace(KeyboardHighlightTextLabelStatic,
        TextLabelStaticConfig(VoiceTextLabelStatic_Text, FontManager::Small, 14, false,
                              juce::Justification::centred,
                              std::nullopt, std::nullopt, VoiceTextLabelStatic_Margin));
```

- [x] In the `KeyboardStrip` factory entry, change the scale caption key `VoiceTextLabelStatic` to `KeyboardHighlightTextLabelStatic`.
- [x] Commit `fix(keyboard): centre the "Keyboard Highlight" caption`; tick; update Status.

## 2. Even margins around the scale divider

- [x] Add a constructor parameter `int sectionGap` to `KeyboardStripConfig` after `scaleCaptionKey` (before `paddingKey`), doc `@param sectionGap Space between the scale section's divider and the controls on either side of it.`, with field `int sectionGap;`, getter `[[nodiscard]] int getSectionGap() const { return sectionGap; }` and row `Fields::member("sectionGap", &KeyboardStripConfig::sectionGap, FieldBounds::nonNegative())`, each placed after its `scaleCaptionKey` counterpart.
- [x] Pass `4` for it in the `KeyboardStrip` factory entry, after `VoiceTextLabelStatic`'s replacement `KeyboardHighlightTextLabelStatic`.
- [x] Insert `original.getSectionGap(),` after `original.getScaleCaptionKey(),` in `ConfigFactoryTests.cpp`'s `KeyboardStripConfig` rebuild.
- [x] In `KeyboardStripComponent::resized()`, replace the two section `setBounds` calls with:

```cpp
    // The 1 is the divider paint() draws at the scale section's left edge.
    scale->setBounds(scaleSection.withTrimmedLeft(1 + config.getSectionGap()));
    voices->setBounds(voiceSection.withTrimmedRight(config.getSectionGap()));
```

- [x] Append to the header doc of `KeyboardStripComponent::resized()`: `The scale and voice sections each keep the config's section gap clear of the divider between them.`
- [x] In the `VoiceSection` factory entry, change the toggle width `60` to `56`, so the three cells fill the section's 162px.
- [x] Run `python scripts/run_unit_tests.py --filter ConfigFactory`.
- [x] Commit `fix(keyboard): even margins either side of the scale divider`; tick; update Status.

## 3. The keyboard box

- [x] Add to `ConfigKeys::StateColorType`, before `VoiceToggleButton_Background`:

```cpp
        VoiceKeyboardBox_Background,                 // The box grouping the Keyboard caption and its toggle
        VoiceKeyboardBox_Outline,                    // That box's outline
```

- [x] Add to `ConfigFactory.cpp`, before the `VoiceToggleButton_Background` emplace:

```cpp
    stateColorConfigs.emplace(VoiceKeyboardBox_Background, StateColorConfig(ColorManager::Background_1));
    stateColorConfigs.emplace(VoiceKeyboardBox_Outline,    StateColorConfig(ColorManager::Foreground_2));
```

- [x] Extend `VoiceSectionConfig`: after `keyboardKey` add `ConfigKeys::StateColorType keyboardBoxBackgroundKey, ConfigKeys::StateColorType keyboardBoxOutlineKey`, and after `rowGap` add `int keyboardBoxInset, float keyboardBoxOutlineWidth, float keyboardBoxRounding`, each with field, getter and `describeFields()` row in the same order (the three numbers `FieldBounds::nonNegative()`); docs:

```cpp
        @param keyboardBoxBackgroundKey Key for the fill of the box around the Keyboard caption and toggle.
        @param keyboardBoxOutlineKey    Key for that box's outline.
        @param keyboardBoxInset         Space between that box's edge and the caption and toggle inside it.
        @param keyboardBoxOutlineWidth  Width of that box's outline.
        @param keyboardBoxRounding      Corner radius of that box.

    [[nodiscard]] ConfigKeys::StateColorType getKeyboardBoxBackgroundKey() const { return keyboardBoxBackgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType getKeyboardBoxOutlineKey()    const { return keyboardBoxOutlineKey; }
    [[nodiscard]] int   getKeyboardBoxInset()        const { return keyboardBoxInset; }
    [[nodiscard]] float getKeyboardBoxOutlineWidth() const { return keyboardBoxOutlineWidth; }
    [[nodiscard]] float getKeyboardBoxRounding()     const { return keyboardBoxRounding; }
```

- [x] Change the `VoiceSection` factory entry to:

```cpp
        VoiceSectionConfig(VoiceTextLabelStatic, VoiceTextLabelDraggable, VoiceToggleButton, GlideOverlapButton,
                           VoiceKeyboardButtonIcon, VoiceKeyboardBox_Background, VoiceKeyboardBox_Outline,
                           58, 48, 56, 22, 3, 2, 1.0f, 3.0f));
```

- [x] Update `ConfigFactoryTests.cpp`'s `VoiceSectionConfig` rebuild to pass the two keys after `original.getKeyboardKey()` and the three numbers after `rowGap`.
- [x] In `VoiceSectionComponent.h`, add after `resized()`:

```cpp
    /** Draws the box grouping the Keyboard caption and its toggle. */
    void paint(juce::Graphics& g) override;
```

  and the private member:

```cpp
    // The Keyboard caption and toggle's shared box from the last resized(), for paint().
    juce::Rectangle<int> keyboardBox;
```

- [x] Change the class doc's "then the computer-keyboard toggle and Always / Overlap" to "then the computer-keyboard toggle, boxed with its caption as a control of its own, and Always / Overlap".
- [x] In `resized()`, replace the third row's three `setBounds` lines with:

```cpp
    keyboardBox = thirdRow.removeFromLeft(config.getCaptionWidth() + config.getValueWidth());
    auto boxContent = keyboardBox.reduced(config.getKeyboardBoxInset());
    keyboardCaption->setBounds(boxContent.removeFromLeft(config.getCaptionWidth() - config.getKeyboardBoxInset()));
    keyboardButton->setBounds(boxContent);
    overlapButton->setBounds(thirdRow.removeFromLeft(config.getToggleWidth()));
```

- [x] Implement `paint()`:

```cpp
void VoiceSectionComponent::paint(juce::Graphics& g)
{
    auto& factory = ConfigFactory::getInstance();
    const auto width = config.getKeyboardBoxOutlineWidth();
    // Inset by half the outline so the stroke lands inside the box.
    const auto box = keyboardBox.toFloat().reduced(width * 0.5f);

    g.setColour(factory.getStateColorConfig(config.getKeyboardBoxBackgroundKey()).getColor(std::nullopt));
    g.fillRoundedRectangle(box, config.getKeyboardBoxRounding());
    g.setColour(factory.getStateColorConfig(config.getKeyboardBoxOutlineKey()).getColor(std::nullopt));
    g.drawRoundedRectangle(box, config.getKeyboardBoxRounding(), width);
}
```

- [x] Run `python scripts/run_unit_tests.py --filter ConfigFactory` and `python scripts/check_comments.py`.
- [x] Commit `feat(keyboard): box the keyboard toggle with its caption`; tick; update Status.

## 4. No corner grip

- [x] In `PluginEditor.cpp`, change `setResizable(true, true);` to `setResizable(true, false);` with the comment `// No corner grip: the standalone window's frame and a host's own frame resize the editor.` above it.
- [x] Commit `fix(editor): drop the bottom-right resize grip`; tick; update Status.

## 5. Documentation

- [x] In `docs/plugin-vision.md` §4.7's Voice section bullet, append: "the Keyboard caption and toggle share an outlined box with a darker background, showing they are a separate control from the voice settings."
- [x] Update `docs/human-documentation/src/Keyboard/KeyboardStripComponent.md`, `KeyboardStripConfig.md`, `VoiceSectionComponent.md`, `VoiceSectionConfig.md` and `docs/human-documentation/src/PluginEditor.md` for this plan's changes, then run `python scripts/check_doc_links.py`.
- [x] Commit `docs: record the keyboard strip polish`; tick; set Status to finished.
