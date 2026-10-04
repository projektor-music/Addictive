# Round 5 — Waveform bar as a header strip, and brighter descriptor labels

The first of five sequenced plans from the third set of 2026-10-04 testing notes: round-5 → round-6 → round-7 → round-8 → round-9.

## Status

- Finished 2026-10-04; all three chapters committed.
- Next: round-6 (`2026-10-04_round-6-pop-out-buttons.md`).
- Drift: `paint()` takes `auto& factory`, since `ConfigFactory`'s getters are non-const.

## Decisions

- The waveform display's view buttons drop their 3px margin, so each is an 18px square as tall as the dropdown beside it, and the visible gap between them shrinks from 10px to the 4px `controlGap`.
- The view name ("Computed", "Measured", "Spectrum") and the Scale and Time captions each sit in a box painted with the dropdown's own fill, outline width and rounding.
- The view name's box starts at the panel's left border and is the name's width plus `labelInset` on each side; the name is centred vertically in the full 18px bar, level with the captions.
- A caption and the dropdown it names are separated by one `controlGap`, so their two outlines do not touch.
- A line in the panel's outline colour runs under the bar, marking it as a header strip.
- Every descriptor label the developer listed uses `Text_main`, the colour the tuning and scale labels already use (the developer's reasoning: they should all read alike).
- That covers the locked slot's Phase/Random/Count, the waveform bar's labels, the LFO's labels including its grid strip, the AHDSR labels, the output module's Volume and the Always/Overlap switch.
- The Always/Overlap switch gets its own text key, so Legato and Scaled keep theirs.

## Files to be touched

| File | Change |
|---|---|
| `src/Graphics/Configs/ConfigFactory.cpp` | View button margin, six label colours, the switch's text key |
| `src/Graphics/Configs/ConfigKeys.h` | `GlideOverlapButton_Text` |
| `src/Generate/Overtone/Units/WaveformDisplayComponent.h` / `.cpp` | `paint()`, `labelBox`, bar layout |
| `src/Generate/Overtone/Units/WaveformDisplayConfig.h` | `labelInset` doc |
| `docs/conventions.md` | Descriptor label colour |
| `docs/human-documentation/src/` | `Generate/Overtone/Units/WaveformDisplayComponent.md`, `WaveformDisplayConfig.md`, `Graphics/Configs/ConfigFactory.md`, `Graphics/Configs/ConfigKeys.md` |

## 1. Waveform bar

Not testable: sizes, boxes and lines are verified by eye (rule 2).

- [x] In `ConfigFactory.cpp`, change `edgeConfigs.emplace(WaveformDisplayButtonIcon_Margin, EdgeConfig(3));` to `EdgeConfig(0)`.
- [x] In `WaveformDisplayComponent.h`, declare before `paintOverChildren`:

```cpp
    /** Paints the panel, then the boxes behind the bar's three labels and the line under the bar. */
    void paint(juce::Graphics&) override;
```

- [x] Below the `labelArea` member, add:

```cpp
    // The box behind the view name: the name's width plus the inset on each side, the bar's full height.
    juce::Rectangle<int> labelBox;
```

- [x] In `WaveformDisplayComponent::resized()`, replace the two caption/menu blocks with:

```cpp
    if (hasTime)
    {
        timeMenu->setBounds(bar.removeFromRight(config.getTimeMenuWidth()));
        bar.removeFromRight(gap);
        timeCaption->setBounds(bar.removeFromRight(config.getTimeCaptionWidth()));
        bar.removeFromRight(gap);
    }

    if (hasScale)
    {
        scaleMenu->setBounds(bar.removeFromRight(config.getScaleMenuWidth()));
        bar.removeFromRight(gap);
        scaleCaption->setBounds(bar.removeFromRight(config.getScaleCaptionWidth()));
        bar.removeFromRight(gap);
    }
```

- [x] In the same method, replace `labelArea = bar.withHeight(config.getLabelHeight()).withTrimmedLeft(config.getLabelInset());` (and any comment directly above it) with:

```cpp
    // The full bar height, so the name centres level with the captions.
    const auto font = FontManager::getInstance().get(config.getLabelFont())
                          .withHeight(resolveTextHeight((float) config.getLabelHeight()));
    const int nameWidth = juce::GlyphArrangement::getStringWidthInt(font, currentView->getDisplayName());

    labelBox = bar.withWidth(juce::jmin(bar.getWidth(), nameWidth + 2 * config.getLabelInset()));
    labelArea = labelBox.withTrimmedLeft(config.getLabelInset());
```

- [x] Add `#include <vector>` to `WaveformDisplayComponent.cpp` if absent, and add before `paintOverChildren`:

```cpp
void WaveformDisplayComponent::paint(juce::Graphics& g)
{
    PanelComponent::paint(g);

    auto& factory = ConfigFactory::getInstance();
    auto& colours = ColorManager::getInstance();

    // The dropdowns' own fill, outline and rounding, so the bar reads as one row of controls.
    const auto& menu = factory.getMenuDropdownConfig(config.getMenuKey());
    const auto fill = colours.get(factory.getStateColorConfig(menu.getBackgroundKey()).getBase());
    const auto outline = colours.get(factory.getStateColorConfig(menu.getOutlineKey()).getBase());

    std::vector<juce::Rectangle<int>> boxes { labelBox };

    if (scaleCaption->isVisible())
        boxes.push_back(scaleCaption->getBounds());

    if (timeCaption->isVisible())
        boxes.push_back(timeCaption->getBounds());

    for (const auto& box : boxes)
    {
        const auto area = box.toFloat().reduced(menu.getOutlineWidth() * 0.5f);

        g.setColour(fill);
        g.fillRoundedRectangle(area, menu.getOutlineRounding());
        g.setColour(outline);
        g.drawRoundedRectangle(area, menu.getOutlineRounding(), menu.getOutlineWidth());
    }

    const auto& panel = factory.getPanelConfig(config.getPanelKey());
    const auto border = getBorderBounds().toFloat();
    const float lineY = border.getY() + (float) config.getViewButtonSize() - panel.getOutlineWidth() * 0.5f;

    g.setColour(colours.get(factory.getStateColorConfig(panel.getOutlineMainKey()).getBase()));
    g.drawLine(border.getX(), lineY, border.getRight(), lineY, panel.getOutlineWidth());
}
```

- [x] In `paintOverChildren()`, replace the whole comment block above `g.setFont(` with `// Painted by the block rather than as a child label, into the box resized() sized to the name.`
- [x] In `WaveformDisplayConfig.h`, replace the `@param labelInset` line with `@param labelInset        Space on each side of the view name inside its box, which starts at the panel's left border, in pixels.`
- [x] Run `python scripts/check_comments.py`.
- [x] Commit `feat(overtone): the waveform bar becomes a header strip with boxed labels`; tick; update Status.

## 2. Descriptor label colour

Not testable: colours are verified by eye (rule 2).

- [x] In `ConfigFactory.cpp`, change `ColorManager::Text_alt` to `ColorManager::Text_main` in the `stateColorConfigs.emplace` entries for `AhdsrTextLabelStatic_Text`, `HarmonicGlobalsTextLabelStatic_Text`, `LfoTextLabelStatic_Text`, `CurveEditorTextLabelStatic_Text`, `OutputTextLabelStatic_Text` and `WaveformDisplay_Label`.
- [x] Replace the two comment lines above `WaveformDisplay_Label` that start `// Text_alt rather than Text_main:` with `// Text_main, the tuning and scale labels' colour, so every descriptor label reads alike.`
- [x] In `ConfigKeys.h`, add after `VoiceToggleButton_Text,` in `StateColorType`: `GlideOverlapButton_Text,                     // The Always / Overlap switch's label`.
- [x] In `ConfigFactory.cpp`, add after the `VoiceToggleButton_Text` entry:

```cpp
    // Its own text key, so the momentary switch reads in the descriptor colour while the two toggles keep theirs.
    stateColorConfigs.emplace(GlideOverlapButton_Text,
        StateColorConfig(ColorManager::Text_main, { {Hover, ColorManager::Text_header}, {Select, ColorManager::White} }));
```

- [x] In the `GlideOverlapButton` `ButtonTextConfig`, change `VoiceToggleButton_Text` to `GlideOverlapButton_Text`.
- [x] Run `python scripts/run_unit_tests.py --filter ConfigFactory` and `python scripts/check_comments.py`.
- [x] Commit `feat(ui): descriptor labels use the tuning labels' colour`; tick; update Status.

## 3. Verification and documentation

- [x] Run `python scripts/run_unit_tests.py` and `python scripts/run_screenshot_tests.py` (this plan's one screenshot run); approve the changed keys with `--approve` only after looking at them with `--details`.
- [x] Append to `docs/conventions.md` → "Usability & design practices", after the "Labels are Title Case" section: a `### A descriptor label uses Text_main (settled 2026-10-04)` heading with the one line `A label naming a control uses Text_main, the colour the tuning and scale labels set, because the developer wants every descriptor label to read alike.`
- [x] Update `docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md`, `WaveformDisplayConfig.md`, `docs/human-documentation/src/Graphics/Configs/ConfigFactory.md` and `ConfigKeys.md` for this plan's changes, then run `python scripts/check_doc_links.py`.
- [x] Commit `docs: record the waveform bar and descriptor label colour`; tick; set Status to finished and name round-6 as next.
