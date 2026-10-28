# Design quality 6 — the layout lint test

Sixth of six sequenced plans (dq-1 → dq-2 → dq-3 → dq-4 → dq-5 → dq-6); this one is **active**.

## Status

- **Last completed:** every chapter; the lint passes.
- **Next:** nothing; the plan is finished.
- **Drift:** the lint compares `getBoundsInParent()` so a transformed child is measured where it draws, scales its clearance with the editor's downscale for an untransformed widget, and adds the measurement to every finding.
- **Findings fixed:** musical-scale and keyboard-scale dropdowns get 5 px left padding, the preset dropdowns 7 px, the pitch-bend range field is 4 px wider, the voice fields take the toggles' 1 px vertical margin, and the first and last harmonic number labels are clipped to their panel.
- **Developer answers (2026-10-28):** the icon buttons look right, so an icon glyph needs only 2 px of clearance; the Glide field fits, so text clearance rounds to the nearest pixel; the Basics slot sits inside the strip and leaves its top edge undrawn; the modulator rack scrolls sideways because the final plugin needs it anyway; the waveform Scale dropdown shrinks from 84 to 64 px.

## Settled decisions

- One unit test builds the whole editor at its minimum, default and maximum size, shows each of the four tabs, and fails on any break of the mechanical rules in `docs/design-standard.md` (developer, 2026-10-27).
- The test cap rises from 58 to 59 for it, under rule 1's "a bug that was actually reported", since every rule it checks was reported at least once (developer).
- Its expectations are invariants from the design standard, not values read off the implementation, so testing rule 2 does not exclude it.
- There is no exemption mechanism: a finding is fixed, never silenced.
- A finding names the rule, the window size, the tab and the component's path of class names and titles.

## Files to be touched

| File | Change |
|---|---|
| `src/Graphics/Components/TextBearing.h` | new: what the lint reads from a text-drawing widget |
| `src/Graphics/Components/General/TextLabelStaticComponent.h/.cpp` | implements `TextBearing` |
| `src/Graphics/Components/Interactive/ButtonTextComponent.h/.cpp`, `ButtonIconComponent.h/.cpp`, `MenuDropdownComponent.h/.cpp`, `TextLabelDraggableComponent.h/.cpp` | implement `TextBearing` |
| `src/PluginEditor.h` | `friend class LayoutLintTests;` |
| `src/Tests/UnitTests/LayoutLintTests.cpp` | new suite "Layout lint" |
| files the findings point at | fixes chosen by `docs/design-standard.md` |
| `docs/conventions.md` | testing rule 5's cap sentence |
| `docs/structure.md` | the two new files |
| `docs/human-documentation/src/...` | mirrors of every touched file (write-only) |

---

## 1. What a text-drawing widget reports

Each widget that draws text into a box says what it draws and where, so the lint measures instead of guessing.

- [x] Create `src/Graphics/Components/TextBearing.h`:
  ```cpp
  #pragma once

  #include <JuceHeader.h>

  /** A widget that draws one run of text into a box, described the way the layout lint measures it. */
  class TextBearing
  {
  public:
      virtual ~TextBearing() = default;

      /** The text the widget draws right now. */
      [[nodiscard]] virtual juce::String getDrawnText() const = 0;

      /** The font it draws with, at the height it resolves. */
      [[nodiscard]] virtual juce::Font getDrawnFont() const = 0;

      /** The box the text is laid into, in the widget's coordinates. */
      [[nodiscard]] virtual juce::Rectangle<int> getTextBox() const = 0;

      /** The box its outline is drawn on, in the widget's coordinates; empty when it draws none. */
      [[nodiscard]] virtual juce::Rectangle<int> getOutlineBox() const = 0;

      /** The outline's thickness; 0 when it draws none. */
      [[nodiscard]] virtual float getOutlineThickness() const = 0;

      /** How the text is justified in its box. */
      [[nodiscard]] virtual juce::Justification getTextJustification() const = 0;

      /** How many lines the text may wrap onto. */
      [[nodiscard]] virtual int getTextMaxLines() const { return 1; }
  };
  ```
- [x] `TextLabelStaticComponent`: text `text`, font config font at `resolveTextHeight()`, text box `getContentBounds()`, no outline, its config justification and `getMaxLines()`.
- [x] `ButtonTextComponent`: text `label`, text box `getContentBounds()`, outline box `getBorderBounds()` with the config's outline width, justification centred.
- [x] `ButtonIconComponent`: text `icon`, text box `getBorderBounds()` (what its paint uses), outline as above, centred.
- [x] `MenuDropdownComponent`: text `getTriggerText()`, text box `getContentBounds()`, outline as above, its config justification.
- [x] `TextLabelDraggableComponent`: the value-plus-unit string its paint draws, text box `getContentBounds()`, outline as above, centred.
- [x] Commit `feat(graphics): text-drawing widgets describe their text box`.

## 2. The lint suite

One suite walks the live editor and reports every break of the mechanical rules.

- [x] `PluginEditor.h` private: `friend class LayoutLintTests;`.
- [x] Raise the cap in `conventions.md` testing rule 5 with "It was raised to 59 on 2026-10-27 for `LayoutLintTests`, under 'a bug that was actually reported'."
- [x] Create `src/Tests/UnitTests/LayoutLintTests.cpp`, `juce::UnitTest("Layout lint", "Graphics")`, which saves and restores the user's editor size exactly as "construction alone leaves the generate tab laid out" does.
- [x] Setup: one `AddictiveAudioProcessor` and editor; assign `AmpEnv` to `Osc1_OutputVolume` and `Lfo1` to `Osc1_Cent` through the router, so the Assign tab has cards.
- [x] For each size in `{ minWidth × minHeight, width × height, maxWidth × maxHeight }` and each `Tab`, call `editor.setSize()` and `editor.selectTab()`, then walk every component whose whole parent chain is showing.
- [x] Rule "inside its parent": a child's bounds lie inside its parent's local bounds, unless the parent is a `juce::Viewport`'s content holder.
- [x] Rule "not elided": for a `TextBearing` with one line, `GlyphArrangement::getStringWidth(font, text)` is at most the text box width; with more lines, at most width × max lines.
- [x] Rule "not clipped": `font.getHeight()` × max lines is at most the text box height + 0.5.
- [x] Rule "clear of its outline": with an outline, a left-justified text's left edge, a right-justified one's right edge, and both edges of a centred one are at least `thickness + 4` inside the outline box; an icon (`ButtonIconComponent`) checks the glyph's measured width instead of the string's.
- [x] Rule "siblings match": two `TextBearing` widgets with outlines under one parent whose outline boxes share a top within 1 px and sit at most 6 px apart horizontally have equal heights, and two buttons among them have equal widths too.
- [x] Each finding is reported with `expect(false, "<rule> at <w>x<h> on <tab>: <path>")`, where the path joins each ancestor's class name and `getTitle()`.
- [x] Run `python scripts/run_unit_tests.py --filter "Layout lint"` and record the findings in this plan's Status.
- [x] Commit `test(graphics): layout lint over the whole editor`.

## 3. Fix every finding

Each finding is fixed by the rule it breaks, in the component's config or layout.

- [x] For each finding, change the element's size, padding, gap or wrapping so it meets `docs/design-standard.md`, keeping every other element's size unless the budget forces a change.
- [x] Group fixes by area, one commit each, `fix(<area>): <what now fits>`.
- [x] Any finding whose fix needs a choice the standard does not settle is left failing and recorded in Status as a question for the developer.
- [x] Run `python scripts/run_unit_tests.py`; every suite passes except findings recorded as questions.
- [x] Run `python scripts/check_comments.py`; it passes.
- [x] Run `python scripts/run_screenshot_tests.py --details` once, open every changed PNG, check it against `docs/design-standard.md`, then `--approve` the keys whose change this plan intended.
- [x] Update `docs/structure.md` and the human-documentation mirrors, and commit `docs(graphics): layout lint`.
