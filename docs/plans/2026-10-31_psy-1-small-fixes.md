# psy-1: Small fixes

**FINISHED.** Order: psy-1 to psy-8; the set makes a full psytrance bass patch possible in the demo.

Clears the small testing notes that need no new system.

## Status

- Last completed: chapter 4, all chapters done.
- Next: psy-2.
- Drift: `DistortionVisualizerComponent` never drew the cuts, so its step needs no change; `EffectPresetTarget` also carries both toggles; `MatrixCellComponent::getResetDefault()` exists so the test can reach the cell's default.
- Decision: the developer chose to keep ±420 and 36 and have `LayoutLintTests` skip "inside its parent" on the pannable canvas, over a first-show zoom-to-fit or smaller defaults.

## Files to be touched

| File | Change |
|---|---|
| `src/Core/Parameters/DomainStateEditableParameter.h/.cpp` | Whole-number option. |
| `src/Mix/UI/UnisonPopupComponent.cpp` | Count uses it. |
| `src/Mix/UI/MatrixCellComponent.cpp` | Output cell double-click default. |
| `src/Modulation/ModulationBarComponent.cpp` | Chip height stops scaling. |
| `src/Graphics/Components/General/HeaderComponent.h/.cpp` | Title width for any text. |
| `src/Effects/Canvas/EffectFaceComponent.cpp` | Equal endpoint cards. |
| `src/Core/Parameters/EffectConfigs.h` | Endpoint spacing, two distortion toggles. |
| `src/Effects/Patch/EffectsPatch.h/.cpp` | Filter toggle accessors. |
| `src/Effects/Distortion/*` | Toggles, processing, editor, visualizer. |
| `res/manual/distortion.md`, `src/Manual/ManualAnchors.h` | New toggles. |
| `src/Tests/UnitTests/*` | Cases below. |

## Layout spec

Distortion editor at its 448 wide size, in the 96 gutters beside the 240 curve.

| Element | Box | Margin | Padding | Font | Text |
|---|---|---|---|---|---|
| Pre Filter | 72 × 24 reduced 2 | right edge on the curve's left edge, top on the curve's top | as DC Filter | as DC Filter | "Pre Filter" |
| Post Filter | 72 × 24 reduced 2 | left edge on the curve's right edge, top on the curve's top | as DC Filter | as DC Filter | "Post Filter" |

- Sum across the curve row: 8 + 24 free + 72 + 240 + 72 + 24 free + 8 = 448.

Effects canvas defaults, in canvas units.

| Element | Value |
|---|---|
| `audioInDefaultX` | -420 |
| `audioOutDefaultX` | 420 |
| `audioInStackGap` | 36 |
| Every endpoint card | The widest of the nine titles, height unchanged. |

## Chapter 1: Mix and bar fixes

The unison count is the "voice count" note, since the keyboard's Voices entry is already `Kind::Int`.

```cpp
// DomainStateEditableParameter, public
/** Makes the range step by one and snaps written values, for an integer lane of a Float entry. */
void setWholeNumbers(bool wholeNumbers) noexcept;
```

- [x] Test first: a whole-number adapter over a Float entry writes 3.0 for a normalised value landing on 2.7, and its range has interval 1.
- [x] Add `setWholeNumbers`, honoured in `getNormalisableRange()` and the write path beside the `Kind::Int` check.
- [x] Add a `bool wholeNumbers` field to `Row` in `UnisonPopupComponent.cpp`, true for Count only, and call the setter.
- [x] Test first: an output cell's reset default normalises to level 0 for channel 1 and every other channel.
- [x] Add an `OutputCellParameter` beside `DetentParameter` whose `getDefaultValue()` returns `0.5f`, built for `Kind::Output` only, leaving declared parameter defaults alone.
- [x] In `ModulationBarComponent::resized()`, replace `layoutRow` with `chip->setBounds(slot.withSizeKeepingCentre(config.getChipWidth(), chip->getFixedHeight().value_or(slot.getHeight())))`, and rewrite the comment, because the bar's height never scales and the row scrolls instead of shrinking.

## Chapter 2: Effects canvas

Endpoint cards were sized from their own title, and "1" is the narrowest digit.

```cpp
// HeaderComponent, public
/** The title block's width for `text`, whatever the header currently shows. */
[[nodiscard]] int getTitleBlockWidthFor(const juce::String& text) const;
```

- [x] Route `getTitleBlockWidth()` through `getTitleBlockWidthFor(titleText())`.
- [x] In `EffectFaceComponent::getFaceSize()`, take the widest `getTitleBlockWidthFor` over `EffectConfigs::instanceName` of every Audio In and Audio Out.
- [x] Set the three constants in `EffectConfigs.h` to the Layout spec values.
- [x] Update every test that pins the old defaults.

## Chapter 3: Distortion filter toggles

Both default on, so existing patches and baselines keep their sound.

```cpp
// EffectConfigs, public
static inline const juce::String distPreFilterID { "fx_dist_pre_filter" };
static inline const juce::String distPostFilterID { "fx_dist_post_filter" };

// EffectsPatch, public
[[nodiscard]] bool isPreFilterOn(int slot) const;
void setPreFilterOn(int slot, bool on);
[[nodiscard]] bool isPostFilterOn(int slot) const;
void setPostFilterOn(int slot, bool on);
```

- [x] Declare both entries beside `distDcFilterID` with the same kind, count and `alwaysOne`.
- [x] Mirror every `distDcFilterHandle` use in `EffectsPatch.cpp`, including both `restoreDefault` calls.
- [x] Test first: with both toggles off, an impulse below the old 20 Hz cut passes the pre and post stages unfiltered at 0 dB drive in a static mode, and with both on the render is unchanged.
- [x] Resolve two raw pointers in `prepareEffect()` as `dcFilterValue` does, and skip `preLow`, `preHigh`, `postLow` and `postHigh` when off, leaving `dcBlocker` to its own toggle.
- [x] Add the two `ButtonTextComponent` toggles to `DistortionEditorComponent`, with a watch each, per the Layout spec.
- [x] Make `DistortionVisualizerComponent` ignore the matching cuts when a toggle is off.
- [x] Add `distPreFilter` and `distPostFilter` anchors with their manual entries, and run `ManualCoverageTests`.

## Chapter 4: Close

- [x] Run `LayoutLintTests` and every unit test, run the screenshot suite once, check the images against the design standard, and approve `EffectsCanvas`.
- [x] Run null tests; nothing baselined may move.
- [x] Update `docs/structure.md` where needed, append human docs without reading them, run `check_comments.py`, and commit `fix(mix): small testing fixes`.
