# Design quality 2 — card insets, clipped dots, labels that fit

Second of six sequenced plans (dq-1 → dq-2 → dq-3 → dq-4 → dq-5 → dq-6); finished.

## Status

- **Last completed:** chapter 5; the plan is finished.
- **Next:** dq-3.
- **Drift:** `ModulationBarComponent::getRequiredWidth()` and its `EditorLayoutTests` case now count a gap at each end, to match the leading chip gap.

## Settled decisions

- Chips sit 3 px inside the assignment bar's box on every side and 3 px apart (developer).
- The amp envelope's knobs shrink to 34 px so the knob row fits its slot; the graph keeps its height (developer).
- The amp envelope's graph moves up onto the card's top outline, and the 3 px it vacates becomes background under the value row (developer: no element changes height).
- The amp envelope's curve starts at the graph's bottom-left corner, and a handle that would sit within its radius of the left edge is drawn and grabbed at that radius.
- The parameter popup's unit moves behind the parameter name as "Name (unit)", and the value field takes the whole row (developer).
- The polarity and remove buttons in a modulator row are both 22 px squares, and polarity reads "±" (developer: side-by-side buttons match).
- Effect knob names render at 12 px and wrap to a second line instead of shrinking (developer).
- Zoom and Slope labels are as wide as their text, their slider starts 4 px after it, and their colon's midpoint sits on the slider's centre (developer).

## Files to be touched

| File | Change |
|---|---|
| `src/Modulation/ModulationBarComponent.cpp` | 3 px inset before the first chip |
| `src/Graphics/Configs/ConfigFactory.cpp` | chip gap, curve paddings, AHDSR paddings and knob, effect labels, row widths, new label config |
| `src/Graphics/Configs/ConfigKeys.h` | new keys listed in each chapter |
| `src/Keyboard/KeyboardStripComponent.cpp` | gap on both sides of the voice section |
| `src/Keyboard/VoiceSectionConfig.h`, `VoiceSectionComponent.cpp` | `captionIndent` and aligned captions |
| `src/Generate/Overtone/Units/HarmonicEditor.h/.cpp` | Zoom and Slope as `TextLabelStaticComponent` |
| `src/Modulation/Ahdsr/AhdsrGraphComponent.cpp` | left-edge handle clamp |
| `src/Graphics/Configs/Components/TextLabelStaticConfig.h`, `src/Graphics/Components/General/TextLabelStaticComponent.cpp` | `maxLines` |
| `src/Effects/Canvas/EffectKnobCellComponent.h` | two-line name height |
| `src/Graphics/Units/ParameterPopupComponent.h/.cpp`, `src/Graphics/Configs/Units/ParameterPopupConfig.h` | unit folded into the name |
| `src/Graphics/Units/ModulationRowComponent.cpp` | "±" label |
| `src/Tests/UnitTests/ConfigFactoryTests.cpp` | round-trips of changed configs, if it names them |
| `docs/structure.md`, `docs/human-documentation/src/...` | mirrors of every touched file (write-only) |

## Layout spec

| Element | Box at default size | Notes |
|---|---|---|
| Assignment bar box | dock width − 24 × 20 | unchanged |
| Chip | 84 × 14, first at bar box x + 3, then every 87 px | 3 px above and below |
| LFO and Mod Wheel plot | editor content less 5 px top and bottom, 10 px left and right | 4 px handle + 1 px outline |
| Voice section | 170 wide (was 166), 4 px gap left and right | columns 58 / 48 / 56 unchanged |
| Voices, Glide, Keyboard caption text | all start 3 + 2 px after their row's left | 4 px clear of the keyboard box outline |
| Zoom / Slope label | text width × 12, shifted so the colon centre is on the slider centre | font Main 11 px |
| Zoom / Slope slider | label right + 4 → zone right | |
| AHDSR card | 357 × 204, padding 0 top, 3 bottom | graph 125, scrollbar 10, knob 34, name 14, value 18 |
| AHDSR knob | 34 × 34, 2 px margin, 30 px dial | was 44 with 4 px margin |
| Effect knob name | cell width × 24, two 12 px lines | window cell stays 72 × 80 |
| Effect face | 176 × 230 (was 220) | rows of 64: knob 40, name 24 |
| Parameter popup value field | full content width | unit column gone |
| Modulator row buttons | polarity 22 × 22, remove 22 × 22, 2 px margins | name loses 2 px |

---

## 1. Assignment bar and curve editors

Chips get an even inset, and the handles on both modulator graphs draw whole.

- [x] `ModulationBarComponent::resized()`: call `row.removeFromLeft(config.getChipGap());` before the chip loop.
- [x] `ConfigFactory.cpp`: `ModulationBar` chip gap `6` → `3`; replace the 14 px chip comment with one sentence saying the chip is inset 3 px on every side of the bar's 20 px box.
- [x] `LfoCurveEditor_Padding` and `ModWheelCurveEditor_Padding`: `EdgeConfig(2, 10, 2, 10)` → `EdgeConfig(5, 10, 5, 10)`.
- [x] Commit `fix(modulation): even chip inset, whole curve handles`.

## 2. Keyboard strip voice section

The voice section clears the keys, and its three captions share one left edge.

- [x] `VoiceSectionConfig`: add `int captionIndent` after `keyboardBoxInset` (constructor parameter, getter `getCaptionIndent()`, `describeFields()` entry with `FieldBounds::nonNegative()`, `@param`: "Pixel indent of every caption's box from its row's left edge, so the three caption texts align inside the keyboard box").
- [x] `ConfigFactory.cpp` `VoiceSection`: pass `3` for `captionIndent`.
- [x] `KeyboardStrip`: voice section width `166` → `170`.
- [x] `KeyboardStripComponent::resized()`: `voices->setBounds(voiceSection.withTrimmedLeft(config.getSectionGap()).withTrimmedRight(config.getSectionGap()));`.
- [x] `VoiceSectionComponent::resized()`: Voices and Glide captions take `row.removeFromLeft(config.getCaptionWidth()).withTrimmedLeft(config.getCaptionIndent())`.
- [x] The Keyboard caption takes `keyboardBox.withWidth(config.getCaptionWidth()).reduced(0, config.getKeyboardBoxInset()).withTrimmedLeft(config.getCaptionIndent())`, and the keyboard button takes `boxContent.withTrimmedLeft(config.getCaptionWidth() - config.getKeyboardBoxInset())`.
- [x] Commit `fix(keyboard): voice section clears the keys, captions align`.

## 3. Zoom and Slope labels

The two harmonic editor labels stop clipping and eliding, and sit on their sliders.

- [x] Add `HarmonicControlTextLabelStatic` to `ConfigKeys::TextLabelStaticType` and `HarmonicControlTextLabelStatic_Text` to `ConfigKeys::StateColorType`.
- [x] `ConfigFactory.cpp`: `HarmonicControlTextLabelStatic_Text` → `StateColorConfig(ColorManager::Text_main)`; `TextLabelStaticConfig(HarmonicControlTextLabelStatic_Text, FontManager::Main, 11, false, juce::Justification::centredLeft)`.
- [x] `HarmonicEditor.h`: `zoomLabel` and `slopeLabel` become `std::unique_ptr<TextLabelStaticComponent>`; `controlLabelWidth(juce::Label&, int)` becomes `[[nodiscard]] int controlLabelWidth(const juce::String& text) const;` and a new `[[nodiscard]] int colonCentreOffset() const;` is declared beside it.
- [x] `controlLabelWidth()` returns `juce::GlyphArrangement::getStringWidthInt(font, text)` for the config's font at its text height, rounded up, with no floor or ceiling.
- [x] `colonCentreOffset()` lays ":" out with `juce::GlyphArrangement::addLineOfText(font, ":", 0.0f, 0.0f)` and returns `juce::roundToInt((font.getDescent() - font.getAscent()) * 0.5f - glyphs.getBoundingBox(0, -1, true).getCentreY())`.
- [x] `resized()`: each label takes `zone.removeFromLeft(controlLabelWidth(text)).translated(0, colonCentreOffset())`, then `zone.removeFromLeft(layout.controlElementGap)`, and the slider takes the rest.
- [x] `createControls()`: build both labels as `TextLabelStaticComponent(ConfigKeys::HarmonicControlTextLabelStatic, "Zoom:")` and `"Slope:"`, with `setInterceptsMouseClicks(false, false)`.
- [x] Commit `fix(overtone): Zoom and Slope labels fit and align`.

## 4. Amp envelope card

The graph meets the card's outline, starts at its corner, and the knobs fit their row.

- [x] Add `AhdsrPanel_Padding` to `ConfigKeys::EdgeType`; `edgeConfigs.emplace(AhdsrPanel_Padding, EdgeConfig(0, 0, 3, 0));` and pass it as `AhdsrPanel`'s padding instead of `Panel_Padding`.
- [x] `AhdsrGraph_Padding`: `EdgeConfig(8, 8, 0, 8)` → `EdgeConfig(8, 8, 0, 0)`.
- [x] `AhdsrGraphComponent::handlePositions()`: clamp every returned point's x to at least `plot.getX() + config.getHandleRadius()`, so paint and hit-test share the clamped point.
- [x] `AhdsrKnob`: fixed size `44, 44` → `34, 34`; `AhdsrKnob_Margin` `EdgeConfig(4)` → `EdgeConfig(2)`.
- [x] Commit `fix(modulation): amp envelope graph meets its frame, knobs fit their row`.

## 5. Two-line labels, effect names, popup unit, row buttons

Text that would shrink or elide wraps instead, and buttons that sit together match.

- [x] `TextLabelStaticConfig`: add `int maxLines = 1` as the last constructor parameter, with getter `getMaxLines()`, a `describeFields()` entry bounded `{ 1, 4 }`, and `@param maxLines How many lines the text may wrap onto before it is fitted horizontally`.
- [x] `TextLabelStaticComponent::paint()`: when `config.getMaxLines() > 1` draw with `g.drawFittedText(text, getContentBounds(), config.getJustification(), config.getMaxLines(), 1.0f)`, otherwise keep `drawText`.
- [x] Add `EffectFaceTextLabelStatic_Margin` (`EdgeConfig(2, 0)`) and give `EffectFaceTextLabelStatic` that margin and `maxLines` 2.
- [x] `EffectKnobCellComponent.h`: `nameHeight = 14` → `24`; `cellHeight` stays `64 + valueHeight`.
- [x] `EffectFace` config: knob label height `14` → `24`, face height `220` → `230`; `EffectFacePanel` fixed height `220` → `230`.
- [x] `ParameterPopupComponent`: delete `unitLabel` and `unitColumnRatio`; the name label's text is `parameter.getLabel().isEmpty() ? name : name + " (" + parameter.getLabel() + ")"`, and `valueField` takes the whole value row.
- [x] `ParameterPopupConfig`: delete `unitKey`, its getter, constructor parameter and `describeFields()` entry; delete `ParameterPopupTextLabelStatic_Unit` and its colour key from `ConfigKeys.h` and `ConfigFactory.cpp`.
- [x] `ModulationRow` config: bipolar width `24` → `22`, remove width `18` → `22`.
- [x] `ModulationRowComponent` and `ModMatrixBlockComponent`: the bipolar toggle's label `"+/-"` → `"±"` (the UTF-8 literal `"\xc2\xb1"`, since the constructor takes a `std::string`).
- [x] Commit `fix(graphics): wrapped effect names, unit beside the name, matching row buttons`.
- [x] Run `python scripts/check_comments.py` and `python scripts/run_unit_tests.py`; both pass.
- [x] Run `python scripts/run_screenshot_tests.py --details` once, open every changed PNG, check it against `docs/design-standard.md`, fix what breaks it, then `--approve` the keys whose change this plan intended.
