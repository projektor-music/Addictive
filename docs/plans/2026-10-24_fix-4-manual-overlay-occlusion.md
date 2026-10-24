# Fix 4 — floating windows hide the manual outlines behind them

Fourth of four sequenced fix plans (fix-1 → fix-2 → fix-3 → fix-4); this one is **finished**.

## Status

- **Last completed:** chapter 1 — plan finished; all four screenshot keys pass.
- **Next:** nothing; the fix set is finished.
- **Drift:** none; validated against `1ea0c0a`.

## Settled decisions

- A manual-mode outline is not drawn where a floating window covers it (developer, 2026-10-24).
- A window occludes everything outside it and every window behind it in the floating layer's child order; it never occludes its own contents.
- An outline a window covers completely is dropped, so it cannot be hovered invisibly.
- Clicks and hover already resolve through `componentBeneath()`, which honours z-order, so only drawing changes.

## Files to be touched

| File | Change |
|---|---|
| `src/Manual/ManualModeOverlayComponent.h/.cpp` | occluders per outline, clipped paint |
| `docs/human-documentation/src/Manual/ManualModeOverlayComponent.md` | history line (write-only) |

---

## 1. Occluded outlines

- [x] `ManualModeOverlayComponent.h`, `Outline` gains a member and keeps its defaulted `==`:
  ```cpp
  /** Floating windows in front of this outline, in editor coordinates; painting excludes them. */
  std::vector<juce::Rectangle<int>> occluders;
  ```
- [x] `ManualModeOverlayComponent.cpp`, anonymous namespace:
  ```cpp
  /** The first FloatingLayerComponent under `root`, or nullptr. */
  FloatingLayerComponent* findFloatingLayer(juce::Component& root);

  /** Every visible child of `layer` in back-to-front order, with its bounds in `editor`'s coordinates. */
  std::vector<std::pair<const juce::Component*, juce::Rectangle<int>>> windowsOf(const FloatingLayerComponent* layer,
                                                                                 juce::Component& editor);

  /** The bounds of every window in front of `component`: all of them when it is in none, else those after its own. */
  std::vector<juce::Rectangle<int>> occludersFor(const juce::Component& component,
                                                 const std::vector<std::pair<const juce::Component*, juce::Rectangle<int>>>& windows);
  ```
  - `findFloatingLayer()` walks depth-first with `dynamic_cast`.
  - `windowsOf()` returns empty for a null layer; it keeps children for which `isVisible()` is true.
  - `occludersFor()` finds the index `i` of the window that `isParentOf(&component)` or is `&component`, and returns the bounds of windows `i + 1 ..`; with no containing window it returns every window's bounds.
- [x] `refreshOutlines()`:
  - Before the component loop: `const auto windows = windowsOf(findFloatingLayer(editor), editor);`.
  - The merge map's value becomes `std::pair<juce::Rectangle<int>, std::vector<juce::Rectangle<int>>>`; the first component of a key sets the occluders with `occludersFor(*component, windows)`, since every member of a key shares a parent.
  - Building `fresh`, skip a key whose area is fully covered:
    ```cpp
    juce::RectangleList<int> visible(area);
    for (const auto& occluder : occluders)
        visible.subtract(occluder);

    if (visible.isEmpty())
        continue;
    ```
- [x] `paint()`, per outline:
  ```cpp
  juce::Graphics::ScopedSaveState state(g);

  for (const auto& occluder : outline.occluders)
      g.excludeClipRegion(occluder);

  g.drawRect(...);   // unchanged
  ```
- [x] Not testable: what is drawn where is verified by eye (testing rule 2).
- [x] Run `python scripts/run_unit_tests.py`, `python scripts/check_comments.py` and `python scripts/check_doc_links.py`.
- [x] Docs: history line in `docs/human-documentation/src/Manual/ManualModeOverlayComponent.md`.
- [x] Commit `fix(manual): floating windows hide the outlines behind them`.
- [x] Run `python scripts/run_screenshot_tests.py` once for the whole fix set; none of the four keys shows the dock, a window or the manual overlay, so all are expected to pass.
- [x] Set this plan's Status to finished.
