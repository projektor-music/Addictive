# Round 2026-10-29, plan 3 — Mod Matrix wheel over cards and a live hover range

Third of seven sequenced plans (rt-1 → rt-2 → rt-3 → … → rt-7); finished.

## Status

- **Last completed:** chapter 1 (9592091) and chapter 2 (4897206) — plan finished.
- **Next:** rt-4.
- **Drift:** none.

## Settled decisions

- The wheel over a card scrolls the card row unless that card's modulator list is taller than its view, in which case the list takes every wheel, even at the end of its travel (developer).
- The cause is `juce::Viewport::useMouseWheelMoveIfNeeded()`, which with scrolling-without-scrollbar allowed consumes every vertical wheel even when the view cannot move, so the card body never passes it on.
- The rule lives in `ViewportVerticalComponent`, so every vertical viewport in the plugin behaves the same way.
- The hover bar on a card's meter is re-read on every analyzer refresh, so toggling polarity or dragging a depth while hovering shows the new range at once; it was computed once on hover-enter and went stale.

## Files to be touched

| File | Change |
|---|---|
| `src/Graphics/Components/Viewport/ViewportVerticalComponent.h/.cpp` | `mouseWheelMove()` override |
| `src/Modulation/Matrix/ModMatrixAnalyzerComponent.h/.cpp` | `setHighlight()` becomes `setHighlightSource()` |
| `src/Modulation/Matrix/ModMatrixStripComponent.cpp` | hover wiring |
| `src/Tests/UnitTests/ViewportVerticalTests.cpp` | two cases, written first |
| `docs/human-documentation/` mirrors of the touched files | write-only |

---

## 1. A vertical viewport takes the wheel only when its content overflows

A view with nothing to scroll must hand the wheel to whatever holds it.

- [x] `ViewportVerticalTests.cpp`, written first, category "a bug that was actually reported": a parent `juce::Component` subclass counting its `mouseWheelMove()` calls holds a `ViewportVerticalComponent` whose viewed component is no taller than the view; a wheel event dispatched to the viewport (`viewport.mouseWheelMove(event, wheel)` with `event.eventComponent == &viewport`) reaches the parent once.
- [x] Second case: content twice the view's height, view scrolled to the bottom, a downward wheel; the parent's count stays 0 and the view position is unchanged.
- [x] Run `python scripts/run_unit_tests.py --filter ViewportVerticalTests` behind the rule 6 banner; the first case fails.
- [x] `ViewportVerticalComponent.h`, public:
  ```cpp
  /** Scrolls while the content is taller than the view, keeping the wheel even at either end; otherwise passes it to the parent. */
  void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;
  ```
- [x] `.cpp`: when `getViewedComponent() != nullptr && getViewedComponent()->getHeight() > getHeight()`, call `useMouseWheelMoveIfNeeded(event, wheel)` and ignore its result; otherwise call `juce::Component::mouseWheelMove(event, wheel)`.
- [x] Rerun the filtered suite; both pass.
- [x] Update the `ViewportVerticalComponent` mirror.
- [x] Commit `fix(ui): a vertical view with nothing to scroll passes the wheel on`, tick, update Status.

## 2. The hover range follows the assignment

A meter bar drawn from a setting must change when that setting does.

- [x] `ModMatrixAnalyzerComponent.h`: replace `setHighlight()` with
  ```cpp
  /** Draws the range `source` returns, normalised, as a bar in `colour`, re-reading it on every refreshFromRouter(); an empty function clears it. */
  void setHighlightSource(std::function<std::optional<juce::Range<float>>()> source, juce::Colour colour);
  ```
  and the member `std::function<std::optional<juce::Range<float>>()> highlightSource;` beside the existing `highlight` and `highlightColour`.
- [x] `.cpp`: `setHighlightSource()` stores both, sets `highlight = highlightSource ? highlightSource() : std::nullopt` and repaints; `refreshFromRouter()` re-reads `highlight` the same way and repaints when it changed.
- [x] `ModMatrixStripComponent.cpp`, the block's `onHoverChanged` lambda: on enter call `analyzer->setHighlightSource([this, index] { return std::optional { rangeOf(index) }; }, accent)`, on leave `analyzer->setHighlightSource({}, accent)`.
- [x] Not testable: the bar is read by eye (testing rule 2).
- [x] Run `python scripts/run_unit_tests.py --filter LayoutLintTests` behind the rule 6 banner; it passes.
- [x] Update the analyzer and strip mirrors.
- [x] Commit `fix(modulation): a card's hover bar follows polarity and depth while hovered`, tick, update Status.
