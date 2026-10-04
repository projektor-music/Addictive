# Round 4 — Waveform display bar and shorter time fields

⛔ Do not start this plan before `2026-10-04_round-3-console-polish.md` is finished; it is the second of two sequenced plans from the second set of 2026-10-04 testing notes.

## Status

- Finished 2026-10-04; all four chapters committed.
- Next: none.
- Drift: none.

## Decisions

- The default skin draws the waveform display's Scale and Time captions centred in their cells.
- All three views (Computed, Measured, Spectrum) start below the bar, so no trace or gridline passes behind the view name or the view buttons; that takes 12px off each view's top (the 18px bar minus the 6px padding).
- The view name ("Computed", "Measured", "Spectrum") sits 8px in from the panel's left border.
- Glide and the amp envelope's attack, hold, decay and release print two decimals below 10 ms, one below 100 ms and none from 100 ms, judged on the rounded value so 9.996 prints `10.0` and 99.96 prints `100`.
- Those five parameters keep their 0.01 ms step; this is a stated exception to the step-matches-decimals convention, by the developer's call.
- The amp envelope card loses 15% of its width (420 to 357px), and the modulator rack to its right takes that space, keeping the 12px gap between them (the developer's reasoning: the shorter time fields no longer need the room, and the modulation cards do).

## Files to be touched

| File | Change |
|---|---|
| `src/Graphics/Configs/ConfigFactory.cpp` | Caption justification, `labelInset`, AHDSR card and panel widths |
| `src/Generate/Overtone/Units/WaveformDisplayConfig.h` | `labelInset` |
| `src/Generate/Overtone/Units/WaveformDisplayComponent.h` / `.cpp` | View below the bar; inset view name |
| `src/Core/Parameters/ParameterFormats.h` / `.cpp` | `adaptiveDecimals` |
| `src/Core/Parameters/ParameterRegistry.cpp` | Glide and the four envelope times use `adaptiveDecimals` |
| `src/Tests/UnitTests/ConfigFactoryTests.cpp` | `WaveformDisplayConfig` rebuild |
| `src/Tests/UnitTests/ParameterFormatsTests.cpp` | One adaptive-decimals case |
| `src/Tests/UnitTests/ParameterRegistryTests.cpp` | Envelope default and note-value texts |
| `docs/conventions.md` | The time-field exception |
| `docs/human-documentation/src/` | `Generate/Overtone/Units/WaveformDisplayComponent.md`, `WaveformDisplayConfig.md`, `Core/Parameters/ParameterFormats.md`, `ParameterRegistry.md`, `Graphics/Configs/ConfigFactory.md` |

## 1. Waveform display bar

Not testable: justification, insets and view bounds are verified by eye (rule 2).

- [x] In `ConfigFactory.cpp`, change the `WaveformDisplayTextLabelStatic` entry's `juce::Justification::centredRight` to `juce::Justification::centred`.
- [x] Extend `WaveformDisplayConfig` with a last constructor parameter `int labelInset` after `controlGap`, documented `@param labelInset        Space between the panel's left border and the view name, in pixels.`, with initialiser `labelInset(labelInset)`, getter `[[nodiscard]] int getLabelInset() const { return labelInset; }` after `getControlGap()`, row `Fields::member("labelInset", &WaveformDisplayConfig::labelInset, FieldBounds::nonNegative()),` after the `controlGap` row, and field `int labelInset;` after `int controlGap;`.
- [x] In the `WaveformDisplayComponent` factory entry, change the closing `WaveformDisplayTextLabelStatic, 36, 84, 32, 64, 4));` to `WaveformDisplayTextLabelStatic, 36, 84, 32, 64, 4, 8));`.
- [x] In `ConfigFactoryTests.cpp`'s `WaveformDisplayConfig` rebuild, change `original.getControlGap());` to `original.getControlGap(), original.getLabelInset());`.
- [x] In `WaveformDisplayComponent::resized()`, change `labelArea = bar.withHeight(config.getLabelHeight());` to `labelArea = bar.withHeight(config.getLabelHeight()).withTrimmedLeft(config.getLabelInset());`.
- [x] In the same method, replace the view-bounds comment and the `content.setTop(...)` line with:

```cpp
    // The view gets the content box below the bar, so no trace or gridline passes behind the view
    // name or the buttons. Starting below getContentTop() as well is a no-op while this panel is
    // headerless -- it is here so giving it a header later cannot quietly put the view behind one.
    auto content = getContentBounds();
    content.setTop(juce::jmax(content.getY(), getContentTop(), border.getY() + size));
```

- [x] In the constructor, replace the comment above `currentView = ...` with `// Added first, so the bar and its label stay in front of it.`
- [x] In `WaveformDisplayComponent.h`, replace the class doc's `it owns exactly one child view which fills the content box the padding leaves over.` with `it owns exactly one child view which fills the content box below the bar.`, and in the constructor's doc replace the paragraph starting `The view is added before the bar` with `The view is added before the bar, so the bar paints in front of it.`
- [x] Run `python scripts/run_unit_tests.py --filter ConfigFactory` and `python scripts/check_comments.py`.
- [x] Commit `fix(overtone): waveform views start below the bar, with an inset view name and centred captions`; tick; update Status.

## 2. Shorter time fields

Testable under rule 1 (formatting with a right answer given by the developer's rule); the cases go in the existing `ParameterFormatsTests.cpp` and `ParameterRegistryTests.cpp`, so the file count is unchanged.

- [x] Add after the `"format prints the requested number of decimals"` case in `ParameterFormatsTests.cpp`, before touching `ParameterFormats`:

```cpp
        beginTest("adaptive decimals print two places under 10, one under 100 and none from 100");
        {
            const auto ms = ParameterFormats::Unit::Milliseconds;
            const auto adaptive = ParameterFormats::adaptiveDecimals;

            expectEquals(ParameterFormats::format(ms, 0.0, adaptive), juce::String("0.00"));
            expectEquals(ParameterFormats::format(ms, 5.256, adaptive), juce::String("5.26"));
            expectEquals(ParameterFormats::format(ms, 9.996, adaptive), juce::String("10.0"));
            expectEquals(ParameterFormats::format(ms, 45.26, adaptive), juce::String("45.3"));
            expectEquals(ParameterFormats::format(ms, 99.96, adaptive), juce::String("100"));
            expectEquals(ParameterFormats::format(ms, 450.4, adaptive), juce::String("450"));
            expectEquals(ParameterFormats::format(ms, 16000.0, adaptive), juce::String("16000"));
        }
```

- [x] In `ParameterRegistryTests.cpp`, change the expected texts `"500.00"` (decay) to `"500"`, `"50.00"` (release) to `"50.0"`, and the note-value case's `"250.00"` to `"250"`; attack's `"2.00"` and hold's `"0.00"` stay.
- [x] Run `python scripts/run_unit_tests.py --filter ParameterFormats` and `--filter ParameterRegistry`, and confirm the new and changed cases fail (the first fails to compile until the constant exists, which counts).
- [x] In `ParameterFormats.h`, add after the `Unit` enum:

```cpp
    /**
        A `decimals` value that prints two places below 10, one below 100 and none from 100, judged
        on the rounded value, so a field keeps three significant digits however large it grows.
    */
    static constexpr int adaptiveDecimals = -1;
```

  and append to `format()`'s `@param decimals` line: `; adaptiveDecimals picks them from the value's size.`

- [x] In `ParameterFormats::format()`, insert before the final `return juce::String(value, decimals);`:

```cpp
    if (decimals == adaptiveDecimals)
    {
        const double magnitude = std::abs(value);

        if (std::round(magnitude * 100.0) < 1000.0)
            return juce::String(value, 2);

        if (std::round(magnitude * 10.0) < 1000.0)
            return juce::String(value, 1);

        // juce::String(value, 0) would fall back to the default format, so a whole number is printed as an integer.
        return juce::String(juce::roundToInt(value));
    }
```

- [x] In `ParameterRegistry.cpp`, replace `const int ampEnvTimeDecimals = decimalsForStep(ParameterConfigs::ampEnvTimeStepMs);` with `const int ampEnvTimeDecimals = ParameterFormats::adaptiveDecimals;`, and replace the comment's first sentence `Every envelope time shares one step, so they share one decimal count by construction rather than by four numbers agreeing.` with `Every envelope time prints three significant digits, keeping the fields short, while the 0.01 ms step keeps short times exact.`
- [x] In the glide registration, replace `decimalsForStep(ParameterConfigs::glideTimeStepMs)` with `ParameterFormats::adaptiveDecimals`.
- [x] Run `python scripts/run_unit_tests.py --filter ParameterFormats`, `--filter ParameterRegistry` and `python scripts/check_comments.py`.
- [x] Commit `feat(parameters): glide and envelope times keep three significant digits`; tick; update Status.

## 3. Narrower amp envelope card

Not testable: a width is verified by eye (rule 2).

- [x] In `ConfigFactory.cpp`, change `420, 209, AhdsrCard_Padding));` in the `Ahdsr` entry and `420, 209, Panel_Padding));` in the `AhdsrPanel` entry to `357, 209, ...` in both; `layoutModulatorDock()` already starts the rack 12px right of the card, so it takes the freed 63px with no change.
- [x] Run `python scripts/run_unit_tests.py` and `python scripts/run_screenshot_tests.py` (this plan's one screenshot run); approve the changed keys with `--approve` only after looking at them with `--details`.
- [x] Commit `feat(modulation): narrow the amp envelope card and widen the modulator rack`; tick; update Status.

## 4. Documentation

- [x] Append to `docs/conventions.md`, directly after the "A parameter's step matches the decimal places its field prints" bullet: `  - **Time fields keep three significant digits (settled 2026-10-04).** Glide and the amp envelope's four times print through `ParameterFormats::adaptiveDecimals` while keeping their 0.01 ms step, the developer's stated exception to step-matches-decimals so the fields stay short.`
- [x] Update `docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md`, `WaveformDisplayConfig.md`, `docs/human-documentation/src/Core/Parameters/ParameterFormats.md`, `ParameterRegistry.md` and `docs/human-documentation/src/Graphics/Configs/ConfigFactory.md` for this plan's changes, recording the card-width reasoning, then run `python scripts/check_doc_links.py`.
- [x] Commit `docs: record the display bar and time field polish`; tick; set Status to finished.
