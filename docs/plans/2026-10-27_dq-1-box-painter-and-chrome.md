# Design quality 1 — one box painter, square chrome, padded menus

First of six sequenced plans (dq-1 → dq-2 → dq-3 → dq-4 → dq-5 → dq-6) cut from the 2026-10-27 testing notes; finished.

## Status

- **Last completed:** chapter 3; the plan is finished.
- **Next:** dq-2.
- **Drift:** `HeaderConfig` has no outline width, so the header's line thickness is a literal `1` in `HeaderComponent::paint()`.

## Settled decisions

- Every box-shaped widget paints its fill and outline through one helper, so a rounded outline never shows background outside it and no stroke leaves its box.
- All header chrome is square with a 1 px outline: header buttons, header-hosted preset menus and their manual buttons, the LFO window and effect window title bars (developer).
- The main window's preset browser and manual-mode button keep their rounding (developer).
- The four main tab buttons keep their rounding, filled with the same rounded shape (developer).
- A header's top, bottom and divider lines are 1 px, so they continue the header buttons' outlines as one line (developer).
- Every dropdown without padding gets 5 px left and right, which leaves 4 px between its 1 px outline and its text.
- The LFO card's six controls are 18 px tall and square (developer).

## Files to be touched

| File | Change |
|---|---|
| `src/Graphics/Components/BoxPainter.h/.cpp` | new: the shared fill-and-outline helper |
| `src/Graphics/Components/Interactive/ButtonTextComponent.cpp` | paints through `BoxPainter` |
| `src/Graphics/Components/Interactive/ButtonIconComponent.cpp` | paints through `BoxPainter` |
| `src/Graphics/Components/Interactive/MenuDropdownComponent.cpp` | paints through `BoxPainter` |
| `src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp` | paints through `BoxPainter` |
| `src/Modulation/ModulationChipComponent.cpp` | paints through `BoxPainter` |
| `src/Modulation/ModulationBarComponent.cpp` | paints through `BoxPainter` |
| `src/Keyboard/VoiceSectionComponent.cpp` | paints through `BoxPainter` |
| `src/Graphics/Components/General/HeaderComponent.cpp` | 1 px lines as filled rows |
| `src/Graphics/Components/CurveEditorComponent.cpp` | grid strip through `layoutRow()` |
| `src/Graphics/Configs/ConfigKeys.h` | `MenuDropdown_Padding` edge key |
| `src/Graphics/Configs/ConfigFactory.cpp` | rounding, outline widths, dropdown padding |
| `docs/conventions.md` | "One header look" bullets |
| `docs/structure.md` | `BoxPainter` entry |
| `docs/human-documentation/src/...` | mirrors of every touched file (write-only) |

## Layout spec

| Element | Box | Outline | Rounding | Text inset |
|---|---|---|---|---|
| Header strip | full width × 20 | 1 px rows at y 0 and y 19, 1 px divider | 0 | unchanged |
| Header buttons (close, minimise, pop-out, window menu, insert toggles, face bypass) | 20 × 20 at y 0 | 1 px inside | 0 | centred |
| Header preset menu and its arrows and manual button | header slot, 20 tall | 1 px inside | 0 | 6 px left (existing padding) |
| Main preset menu, its buttons, manual-mode toggle | unchanged | 2 px inside | 4 | unchanged |
| Tab buttons | unchanged | 1 px inside | 4, fill rounded to match | centred |
| Dropdowns listed in chapter 3 | unchanged | 1 px inside | unchanged except LFO 0 | 5 px left and right |
| LFO Grid X, Grid Y, Grid Snap, Trigger, Timebase, Rate | column × 18 (22 band less 2 px margin each side) | 1 px inside | 0 | centred |

---

## 1. The box painter

One helper decides how a box's fill and outline are drawn, so the corner bleed and the half-outside stroke are fixed once.

- [x] Create `src/Graphics/Components/BoxPainter.h` with `python scripts/new_file.py` (or by hand if no template fits):
  ```cpp
  #pragma once

  #include <JuceHeader.h>

  /**
      Draws a box's fill and outline as one shape.

      The outline is stroked wholly inside `box`, and the fill uses the outline's outer rounding, so no
      fill shows outside a rounded outline and no stroke reaches past the box.
  */
  namespace BoxPainter
  {
      /** Fills `box` with `fill`, then strokes `outlineWidth` of `outline` inside its edge; a width of 0 draws no outline. */
      void paint(juce::Graphics& g, juce::Rectangle<float> box, juce::Colour fill, juce::Colour outline,
                 float outlineWidth, float rounding);

      /** Strokes only the outline, inside `box`'s edge. */
      void paintOutline(juce::Graphics& g, juce::Rectangle<float> box, juce::Colour outline,
                        float outlineWidth, float rounding);
  }
  ```
- [x] `BoxPainter.cpp`: `paint()` fills with `fillRect(box)` when `rounding <= 0` and `fillRoundedRectangle(box, rounding)` otherwise, then calls `paintOutline()`.
- [x] `paintOutline()` returns when `outlineWidth <= 0`; with `rounding <= 0` it calls `g.drawRect(box, outlineWidth)`, otherwise `g.drawRoundedRectangle(box.reduced(outlineWidth * 0.5f), juce::jmax(0.0f, rounding - outlineWidth * 0.5f), outlineWidth)`.
- [x] `ButtonTextComponent::paint()`: replace the `fillRect` / `drawRoundedRectangle` pair with `BoxPainter::paint(g, border.toFloat(), hoverAdjusted(background), hoverAdjusted(outline), config.getOutlineWidth(), config.getOutlineRounding())`.
- [x] `ButtonIconComponent::paint()`: the same replacement with `resolveColor(...)`.
- [x] `MenuDropdownComponent::paint()`: the same replacement.
- [x] `TextLabelDraggableComponent::paint()`: fill first with `BoxPainter::paint(g, border.toFloat(), background, outline, config.getOutlineWidth(), 0.0f)` and delete the trailing `drawRect`, keeping `paintModulation(g)` last; the text is drawn after the box.
- [x] `ModulationChipComponent::paint()`: `BoxPainter::paint(g, border, accent.withAlpha(opacity), accent, config.getOutlineWidth(), config.getOutlineRounding())`.
- [x] `ModulationBarComponent::paint()`: `BoxPainter::paint(g, area, background, outline, config.getOutlineWidth(), config.getOutlineRounding())`.
- [x] `VoiceSectionComponent::paint()`: `BoxPainter::paint(g, keyboardBox.toFloat(), ...)`, deleting its own half-width inset.
- [x] Update `docs/structure.md` and add `docs/human-documentation/src/Graphics/Components/BoxPainter.md` from `_process.md`.
- [x] Commit `feat(graphics): one box painter for every box-shaped widget`.

## 2. Square header chrome

Header lines and header buttons become one 1 px line system with no rounding.

- [x] `HeaderComponent::paint()`: replace the three `drawLine(..., 2)` calls with `const int line = juce::roundToInt(config.getOutlineWidth());` then `g.fillRect(0, 0, getWidth(), line)`, `g.fillRect(0, getHeight() - line, getWidth(), line)` and `g.fillRect(barrierX, 0, line, getHeight())`.
- [x] In the same function pass `lowerY - 1` instead of `lowerY - 2` to both `drawHeaderBars` and `drawHeaderBarsFloating`, since the bottom line is now one row.
- [x] `ConfigFactory.cpp`: set outline width `1.0f` and rounding `0.0f` on `CloseButton`, `MinimizeButton`, `PopOutButton`, `FloatingWindowCloseButton`, `FloatingWindowMenuButtonIcon`, `InsertSlotToggleButton`, `EffectFaceBypassButton`, `PresetBrowserButtonIcon` and `PresetBrowserMenuDropdown`.
- [x] Set `TabButton` outline width to `1.0f`, keeping rounding `4.0f`.
- [x] Leave `PresetBrowserButtonIconMain`, `PresetBrowserMenuDropdownMain` and `ManualModeButtonIcon` as they are.
- [x] `conventions.md` → "One header look": replace "in the close button's colours, outline and rounding" with "square, with a 1 px outline that continues the header's own 1 px lines" and add "The main window's preset browser and manual-mode toggle keep their rounding."
- [x] Commit `fix(graphics): square header chrome on one 1 px line`.

## 3. Padded dropdowns and the LFO row

Every dropdown's text clears its outline, and the LFO card's six controls match.

- [x] Add `MenuDropdown_Padding` to `ConfigKeys::EdgeType` in alphabetical place, and `edgeConfigs.emplace(MenuDropdown_Padding, EdgeConfig(5, 0));` in `ConfigFactory.cpp`.
- [x] Pass `std::nullopt, std::nullopt, std::nullopt, MenuDropdown_Padding` (fixed width, fixed height, margin, padding) to `ConsoleMenuDropdown`, `FloatingWindowMenuDropdown`, `ConsoleCompletionMenuDropdown`, `InsertSlotMenuDropdown`, `EffectsCanvasMenuDropdown`, `WaveformDisplayMenuDropdown` and `ModulationChipMenuDropdown`.
- [x] `LfoMenuDropdown`: rounding `0.0f` and padding `MenuDropdown_Padding`, keeping its margin and centred justification.
- [x] `LfoSnapButton`: rounding `0.0f`.
- [x] `CurveEditorComponent::resized()`: place the three labels and three controls through one-element `layoutRow()` calls instead of `setBounds()`, so the grid strip scales exactly as the card's bottom row does.
- [x] Commit `fix(graphics): dropdown text clears its outline, LFO controls match`.
- [x] Run `python scripts/check_comments.py` and `python scripts/run_unit_tests.py`; both pass.
- [x] Run `python scripts/run_screenshot_tests.py --details` once, open every changed PNG, check it against `docs/design-standard.md`, fix what breaks it, then `--approve` the keys whose change this plan intended.
