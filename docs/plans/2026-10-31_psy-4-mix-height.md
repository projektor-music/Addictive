# psy-4: Mix tab by height

⛔ Do not start until psy-3 is finished; order: psy-1 to psy-8.

Rebuilds the strips around a fader and gives each matrix cell two rows, with the tab scrolling vertically.

## Status

- FINISHED: all three chapters.
- Drift: `ChannelStripConfig` also gained `faderKey`, so the fader's style stays config-driven.
- Drift: Pan and Width knobs moved from 40 to 36 at their registration, and `MatrixCellField` stays the readout style.
- Drift: `EditableParameter::getFieldLabel()` lets the Volume readout draw "0.00" in its 40px while typed entry keeps dB.
- Drift: the `MixTab` screenshot entry now renders at `authoredHeight`.

## Files to be touched

| File | Change |
|---|---|
| `src/Mix/UI/ChannelStripComponent.h/.cpp`, `ChannelStripConfig.h` | Fader layout. |
| `src/Mix/UI/MatrixCellComponent.h/.cpp`, `MixMatrixConfig.h` | Two rows, detune knob. |
| `src/Mix/UI/MixTabComponent.h/.cpp` | Fixed strips, centred, new height. |
| `src/Graphics/Configs/ConfigFactory.cpp`, `ConfigKeys.h` | Values, `MatrixDetuneKnob`. |
| `res/manual/mix.md` | Fader and detune. |

## Layout spec

Sizes in logical pixels at 1300 × 700, where the visible 321 scrolls through 554 of content.

| Element | Box | Margin | Padding | Font | Text |
|---|---|---|---|---|---|
| Matrix header row | full × 16 | 2 below | | 10 mono | "M1", "Ch 1" as today |
| Matrix row | full × 38 | 2 below | | | |
| Cell | 78 × 38 | | 1 sides | | |
| Amount field | 76 × 18 | | 4 | 10 mono | "-100.0 %" |
| Mode box, modulation cell | 76 × 18 | 2 above | 4 | 10 | "PM" |
| Count box, output cell | 56 × 18 | 2 above | 4 | 10 | "x8" |
| Detune knob | 18 × 18 | 2 left | | | |
| Strip row | centred, 956 × 200 | 12 above, 4 below | | | |
| Strip | 116 × 200 | 4 between | 4 | | |
| Title | 108 × 16 | 4 below | 4 | 11 | "Channel 8" |
| Fader | 22 × 156 | | | | |
| Meter | 14 × 156 | 4 left | | | |
| Volume readout | 40 × 14 | 2 above | 0 | 10 mono | "-60.0" |
| Mute, Solo | 60 × 18 each, stacked | 2 between | 4 | 10 | "Mute", "Solo" |
| Pan, Width labels | 60 × 12 | 4 above | 0 | 10 | "Pan", "Width" |
| Pan, Width knobs | 36 × 36, centred in 60 | | | | |
| Pan, Width readouts | 60 × 14 | | 0 | 10 mono | "L100", "200" |

- Sum down the matrix: 16 + 2 + 8 × 40 - 2 = 336.
- Sum down the tab: 336 + 12 + 200 + 4 = 552, which becomes `authoredHeight`.
- Sum across a cell's second row: 56 + 2 + 18 = 76.
- Sum across a strip: 4 + 40 + 8 + 60 + 4 = 116, with the 40 holding fader, gap and meter.
- Sum down a strip's right column: 18 + 2 + 18 + 4 + 62 + 4 + 62 = 170 of 172.
- Sum down a strip's left column: 156 + 2 + 14 = 172.
- Sum across the row: 8 × 116 + 7 × 4 = 956 of 1288, and the 332 left is side space, as asked.
- At the minimum size the editor's scale step shrinks the row, and the tab keeps scrolling.

## Chapter 1: Matrix cell

Detune binds the unison entry's lane, one knob per output cell.

```cpp
// MatrixCellComponent, private
std::unique_ptr<DomainStateEditableParameter> detuneEditable;
std::unique_ptr<KnobComponent> detuneKnob;

// MixMatrixConfig, new constructor parameters and getters
ConfigKeys::KnobType detuneKnobKey;
int rowInnerGap, cellSideInset, detuneKnobSize;
```

- [x] Add the fields with `describeFields()` entries, drop `secondaryWidth`, and set rowHeight 38, rowGap 2, `rowInnerGap` 2, `cellSideInset` 1, `detuneKnobSize` 18.
- [x] Register `MatrixDetuneKnob` at 18 × 18 with arc 2.
- [x] Build `detuneKnob` for `Kind::Output` over `MixConfigs::unisonDetuneLane` with display range 0..`unisonDetuneMax`, anchored to `ManualAnchors::mixUnison`.
- [x] Rewrite `resized()` per the Layout spec.

## Chapter 2: Strip

- [x] Replace the Volume knob and its label with `FaderComponent(ChannelStripFader, *parameter)`, keeping its modulation target and its readout.
- [x] Add `faderHeight`, `volumeColumnWidth` and `stripWidth` to `ChannelStripConfig` as 156, 40 and 116.
- [x] Lay out the left column as fader, meter and readout, and the right column as Mute, Solo, Pan and Width, per the Layout spec.
- [x] Centre fixed-width strips in `MixTabComponent::resized()`, and set `authoredHeight` to 552.

## Chapter 3: Close

Screens are verified by eye: not testable beyond the suites named here.

- [x] Update the manual entries, and run `ManualCoverageTests`.
- [x] Run `LayoutLintTests` and every unit test, run the screenshot suite once, check the images against the design standard, and approve `MixTab`.
- [x] Update `docs/structure.md`, append human docs without reading them, run `check_comments.py`, and commit `feat(mix): the tab grows by height`.
