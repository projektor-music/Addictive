# Round 7 — The waveform display's options become a bar of icons and dropdowns

The waveform display's single caret menu is replaced by three radio icon buttons for the views in the
top-right corner, with a captioned dropdown beside them for each option the current view has.

## Status

- Last completed: chapter 3; the plan and the seven-plan set are finished (only `OvertoneComponent::OvertoneComponent` changed, and was approved).
- Next: nothing.
- Drift: none known.

## Decisions

- Left to right at the top-right: Computed (Phosphor `wave-sine`, U+EA9A), Measured (`waveform`, U+E802), Spectrum (`chart-bar`, U+E150).
- The view buttons are momentary and the block sets their toggle state, so exactly one shows Select and clicking it again does nothing.
- Left of them, Scale (Normalised / Absolute) then Time (the configured window lengths), each a caption plus a dropdown, shown only when the current view supports it.
- The view's name stays drawn at the top-left, in whatever width the bar leaves.

## Files to be touched

| File | Change |
|---|---|
| `src/Generate/Overtone/Units/WaveformDisplayConfig.h` | View buttons, caption key, bar widths |
| `src/Generate/Overtone/Units/WaveformDisplayComponent.h` / `.cpp` | The bar replaces the menu |
| `src/Graphics/Configs/ConfigKeys.h`, `ConfigFactory.cpp` | `WaveformDisplayTextLabelStatic`, new config arguments |
| `src/Tests/UnitTests/ConfigFactoryTests.cpp` | Round-trip rebuild follows the config |
| `docs/human-documentation/` | The block's controls |

## 1. The config

- [x] Rename `optionsButtonKey`/`optionsButtonSize` to `viewButtonKey`/`viewButtonSize` everywhere (parameter, field, getter `getViewButtonKey()`/`getViewButtonSize()`, `describeFields()` row), documented as the three view buttons' style and side length.
- [x] Append these constructor parameters after `spectrumViewKey`, each with a field, a getter named `get<Name>()` and a `describeFields()` row (the ints `FieldBounds::nonNegative()`):

```cpp
        @param captionKey        Key for the Scale and Time captions.
        @param scaleCaptionWidth Width of the Scale caption, in pixels.
        @param scaleMenuWidth    Width of the Scale dropdown, in pixels.
        @param timeCaptionWidth  Width of the Time caption, in pixels.
        @param timeMenuWidth     Width of the Time dropdown, in pixels.
        @param controlGap        Gap between neighbouring controls in the bar, in pixels.

                          ConfigKeys::TextLabelStaticType captionKey,
                          int scaleCaptionWidth, int scaleMenuWidth,
                          int timeCaptionWidth, int timeMenuWidth, int controlGap
```

- [x] Rewrite the config's class comment lines about the options button and the menu key to describe the view buttons and the two dropdowns, one sentence each.
- [x] Add `WaveformDisplayTextLabelStatic, // The Scale and Time captions in the waveform display's bar` to `ConfigKeys::TextLabelStaticType`, with the factory entry `TextLabelStaticConfig(WaveformDisplay_Label, FontManager::Small, 13, false, juce::Justification::centredRight)`.
- [x] Append `WaveformDisplayTextLabelStatic, 36, 84, 32, 64, 4` to the `WaveformDisplayComponent` factory entry, and reword the `WaveformDisplayMenuDropdown` entry's comment to say it styles the two option dropdowns.
- [x] Update `ConfigFactoryTests.cpp`'s `WaveformDisplayConfig` round-trip to the renamed getters and the six new arguments.
- [x] Commit `refactor(waveform): the display's config describes a bar of view buttons and dropdowns` with chapter 2, since this chapter alone does not compile.

## 2. The bar

- [x] In `WaveformDisplayComponent.h`, replace the `MenuListComponent.h` include with `<array>`, `Graphics/Components/Interactive/MenuDropdownComponent.h` and `Graphics/Components/General/TextLabelStaticComponent.h`.
- [x] Delete `optionsButton`, `optionsMenu`, `refreshMenuNodes()`, `buildMenuNodes()`, `toggleOptionsMenu()`, `iconCaretDown` and the three `view.*` ids, and add these private members:

```cpp
    /** Pushes the current view onto the view buttons and both dropdowns, shows only the options it supports, and lays the bar out again. */
    void refreshControls();

    // One per ViewType, in that enum's order, which is also left to right.
    std::array<std::unique_ptr<ButtonIconComponent>, 3> viewButtons;

    std::unique_ptr<TextLabelStaticComponent> scaleCaption;
    std::unique_ptr<MenuDropdownComponent> scaleMenu;
    std::unique_ptr<TextLabelStaticComponent> timeCaption;
    std::unique_ptr<MenuDropdownComponent> timeMenu;

    // What resized() left of the bar for the view's name.
    juce::Rectangle<int> labelArea;
```

- [x] In the constructor, after adding the view, build each view button from `config.getViewButtonKey()` and its glyph with `onClick` calling `switchToView()` for its type; build `scaleMenu` from `config.getMenuKey()` with the nodes `{ "Normalised", scaleNormalisedId }, { "Absolute", scaleAbsoluteId }` and `onSelect` calling `setScaleMode()`; build `timeMenu` with one node per `config.getTimeOptionsMilliseconds()` entry labelled `juce::String(ms, 0) + " ms"` and id `timeLeafId(ms)`, `onSelect` calling `currentView->setWindowMilliseconds()`; build both captions ("Scale", "Time") from `config.getCaptionKey()`; add all of them, then call `refreshControls()`.
- [x] Implement `refreshControls()`: each view button's `setToggleState(type == viewType, juce::dontSendNotification)`; Scale caption and menu visible only when `currentView->supportsScaleModes()`, its selection pushed with `setSelectedId()`; Time likewise with `supportsTimeBase()` and `timeLeafId(currentView->getWindowMilliseconds())`; then `resized()`.
- [x] In `switchToView()`, call `refreshControls()` where `refreshMenuNodes()` was.
- [x] Rewrite `resized()`: a bar `config.getViewButtonSize()` tall along the border box's top; take the three view buttons off its right in reverse order with `getControlGap()` between; then, when visible, the Time menu and caption, a gap, the Scale menu and caption; store what remains as `labelArea`.
- [x] In `paintOverChildren()`, draw the name into `labelArea` instead of computing one from the button size.
- [x] Rewrite the class comment's menu paragraphs to describe the buttons and dropdowns, one sentence each, and the `switchToView()`/`setScaleMode()` doc lines that cite a menu.
- [x] Run the unit tests; commit `feat(waveform): view buttons and option dropdowns replace the options menu`; tick both chapters; update Status.

## 3. Close the set

- [x] Run `python scripts/run_screenshot_tests.py` once and approve, with `--approve`, each key whose differences are this set's UI changes.
- [x] Update every `docs/human-documentation/` file mirroring a source file this plan changed.
- [x] Commit `test(screenshots): approve the 2026-10-03 round's UI changes`; tick; update Status to finished.
