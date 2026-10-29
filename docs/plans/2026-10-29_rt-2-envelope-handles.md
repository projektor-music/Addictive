# Round 2026-10-29, plan 2 — amp envelope handles sit on the line

Second of seven sequenced plans (rt-1 → rt-2 → … → rt-7); finished.

## Status

- **Last completed:** chapter 1 (3896102) — plan finished.
- **Next:** rt-3.
- **Drift:** `ConfigFactoryTests.cpp` also constructs this config, so it gained the new argument.

## Settled decisions

- Every handle is drawn at its true position, over the graph's frame, instead of being pulled right by its radius (developer).
- A handle at time zero is therefore centred on the frame's left line and shows as a half circle at the component's edge, as a zero-level handle already does at the bottom.
- An attack, decay or release tension handle is hidden, and cannot be grabbed, while its stage is drawn narrower than `minTensionStageWidth` (developer); the LFO and other curve editors are untouched.
- `minTensionStageWidth` is 5 px, about 37 ms at the default zoom, inside the developer's 30–40 ms.
- Keyboard navigation keeps all seven sub-items, so a hidden tension handle stays reachable by key.

## Files to be touched

| File | Change |
|---|---|
| `src/Modulation/Ahdsr/AhdsrGraphConfig.h` | new `minTensionStageWidth` field |
| `src/Modulation/Ahdsr/AhdsrGraphComponent.h/.cpp` | no left clamp, handles drawn last, tension visibility |
| `src/Graphics/Configs/ConfigFactory.cpp` | the new constructor argument |
| `docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphComponent.md`, `AhdsrGraphConfig.md` | mirrors (write-only) |

## Layout spec

| Element | Box | Rule |
|---|---|---|
| Boundary handle | 8 × 8 circle (radius 4) centred on its true point | drawn after the frame outline, clipped only by the component's bounds |
| Tension handle | 6 × 6 hollow circle (radius 3) centred on its stage midpoint | shown only when its stage is at least 5 px wide |
| Handle outside the frame | centre left of the border box's left edge or right of its right edge | not drawn and not grabbable |

---

## 1. Handles at their true positions

The clamp that kept a handle whole inside the frame put it where the line is not.

- [x] `AhdsrGraphConfig.h`: add `float minTensionStageWidth` as the constructor argument right after `grabRadius`, a member after `grabRadius`, `[[nodiscard]] float getMinTensionStageWidth() const { return minTensionStageWidth; }`, an `@param minTensionStageWidth The narrowest drawn stage, in pixels, whose tension handle is shown.`, and `Fields::member("minTensionStageWidth", &AhdsrGraphConfig::minTensionStageWidth, FieldBounds::nonNegative())` after the `grabRadius` row.
- [x] `ConfigFactory.cpp`, `ahdsrGraphConfigs.emplace(AhdsrGraph, ...)`: the third float row becomes `4.0f, 3.0f, 9.0f, 5.0f,`.
- [x] `AhdsrGraphComponent.cpp`, `handlePositions()`: delete the `leftmost` clamp and its comment; the header's contract becomes `/** Where each of the seven handles sits, in component coordinates, on the drawn curve. */`.
- [x] Add private to the header:
  ```cpp
  /** Whether `handle` is drawn and grabbable: a boundary handle when its centre lies within the border box's width, a tension handle also only while its stage is at least getMinTensionStageWidth() wide. */
  [[nodiscard]] bool isHandleShown(Handle handle, juce::Point<float> position, const SegmentWidths& widths) const;
  ```
- [x] Implement it: false when `position.x < getBorderBounds().getX()` or `position.x > getBorderBounds().getRight()`; for `AttackTension`, `DecayTension`, `ReleaseTension` also false when `widths.attack`, `widths.decay` or `widths.release` respectively is below `config.getMinTensionStageWidth()`; true otherwise.
- [x] `handleAt()`: skip every index whose `isHandleShown(static_cast<Handle>(i + 1), positions[i], widths)` is false, computing `widths` once with `currentWidths(plot)`.
- [x] `paint()`: move the handle drawing out of the `ScopedSaveState` block to after `g.drawRect(border, ...)`, drawing only handles for which `isHandleShown()` is true; the curve, fill and dividers stay clipped to the border box.
- [x] Not testable: positions and visibility are read by eye (testing rule 2).
- [x] Run `python scripts/run_unit_tests.py --filter LayoutLintTests` behind the rule 6 banner; it passes.
- [x] Update the two mirrors.
- [x] Commit `fix(modulation): amp envelope handles sit on the line and steep stages hide their tension handle`, tick, update Status.
