# Mod Matrix 5 — adding a modulator from a strip

Fifth of five sequenced Mod Matrix plans (mm-1 → mm-2 → mm-3 → mm-4 → mm-5); this one is **finished**.

## Status

- **Last completed:** chapter 1; this plan is finished.
- **Next:** nothing; the Mod Matrix set is finished.
- **Drift:** none; validated against `30a80d1` plus mm-1 to mm-4 as written.

## Settled decisions

- Dropping a compact-bar chip on a strip, or Enter while armed with the strip selected, adds that modulator at 0 depth (developer, 2026-10-24).
- A modulator already on the strip is left exactly as it is, so a drop never resets a depth.
- Strips still appear only by modulating a parameter.
- A chip drag starts after the pointer moves 5 px, and a press that became a drag never arms on release.
- A chip drag carries `"modulator:<id>"` as its description, and only a strip accepts it.
- Dropping a chip on a parameter control is not part of this set.

## Files to be touched

| File | Change |
|---|---|
| `src/Modulation/ModulationUiState.h/.cpp` | drag description encode and decode |
| `src/Modulation/ModulationChipComponent.h/.cpp` | starts a drag past the threshold, never arms after one |
| `src/Modulation/Matrix/ModMatrixStripComponent.h/.cpp` | drop target, Enter while armed |
| `src/PluginEditor.h` | the editor is the drag container |
| `res/manual/mod-matrix.md`, `res/manual/modulation.md` | how to add a modulator from a strip |
| `docs/plugin-vision.md` | §4.4 status line |
| `docs/human-documentation/src/...` | history lines (write-only) |

---

## 1. Chip drag onto a strip, and Enter while armed

A chip becomes draggable, and a strip takes the modulator dropped on it or armed while it is selected.

- [x] `ModulationUiState.h`, public statics after `findSource()`:
  ```cpp
  /** The drag description a chip carries for `source`: "modulator:" followed by its id. */
  [[nodiscard]] static juce::var dragDescriptionFor(ModulationSourceId source);

  /** The modulator a drag description names, or None for one that names no listed modulator. */
  [[nodiscard]] static ModulationSourceId sourceFromDragDescription(const juce::var& description);
  ```
  - `.cpp`: a `const juce::String dragPrefix = "modulator:";` in an anonymous namespace; encode is `dragPrefix + juce::String((int) source)`; decode returns None unless the string starts with the prefix and `findSource()` finds the parsed id.
- [x] `ModulationChipComponent.h`: `void mouseDrag(const juce::MouseEvent& e) override;` documented "Starts dragging this modulator once the pointer has moved past the threshold, unless the press was a right-click."; private member `bool dragStarted = false;` commented "Whether this press became a drag, so its release does not also arm.".
- [x] `ModulationChipComponent.cpp`:
  - `constexpr int dragThreshold = 5;` in an anonymous namespace, commented "Pixels a press must travel before it is a drag rather than a click; a feel value."
  - `pressBegan()` first sets `dragStarted = false;`.
  - `mouseDrag()`:
    ```cpp
    if (popupPress || dragStarted || e.getDistanceFromDragStart() < dragThreshold)
        return;

    if (auto* container = juce::DragAndDropContainer::findParentDragContainerFor(this))
    {
        dragStarted = true;
        container->startDragging(ModulationUiState::dragDescriptionFor(source), this);
    }
    ```
  - `clicked()` begins with `if (dragStarted) { dragStarted = false; return; }`.
  - The class doc gains "**Dragging it onto a Mod Matrix strip** adds its modulator there; a drag never arms."
- [x] `PluginEditor.h`: the editor also derives `public juce::DragAndDropContainer`, documented in the class comment as "the container a chip drag runs in".
- [x] `ModMatrixStripComponent.h`: the class also derives `public juce::DragAndDropTarget`, and gains:
  ```cpp
  /** Whether `details` is a chip drag, the only drag a strip takes. */
  bool isInterestedInDragSource(const SourceDetails& details) override;

  /** Adds the dropped modulator to this strip's target. */
  void itemDropped(const SourceDetails& details) override;

  /** Enter while a modulator is armed adds it to this strip's target; otherwise it does nothing and returns false. */
  bool activate() override;
  ```
  - Private: `/** Adds `source` onto this strip's target at 0 depth, unipolar, unless it is already there. */ void addModulator(ModulationSourceId source);`.
- [x] `ModMatrixStripComponent.cpp`:
  - `isInterestedInDragSource()` returns `ModulationUiState::sourceFromDragDescription(details.description) != ModulationSourceId::None`.
  - `itemDropped()` calls `addModulator()` with the decoded source.
  - `activate()`: `const auto armed = state.getArmed(); if (armed == ModulationSourceId::None) return false; addModulator(armed); return true;`.
  - `addModulator()`: return when `source` is None or `router.findAssignment(source, target) >= 0`; else `router.assign(source, target, 0.0f, false)`.
  - The new block appears on the tab's next watch tick, since the assignment list changed.
- [x] Not testable: the drag needs a live drag container and the rest is two router calls already covered (testing rule 2).
- [x] Run `python scripts/run_unit_tests.py`.
- [x] Docs:
  - `res/manual/mod-matrix.md`, `## Strip`'s Expert band gains "Drag a modulator's chip from the bar onto a strip, or arm it and press Enter on the strip, to add it at zero depth."
  - `res/manual/modulation.md`, `## Modulator Chip`'s Expert band gains "Drag a chip onto a strip on the Assign tab to add that modulator there."
  - `docs/plugin-vision.md`, at the end of §4.4 "Implementation design": "- **Status 2026-10-24 — built** by the five-plan set mm-1..mm-5."
  - History lines in the `ModulationUiState.md`, `ModulationChipComponent.md`, `ModMatrixStripComponent.md` and `PluginEditor.md` mirrors: "2026-10-24: a chip drags onto a Mod Matrix strip to add its modulator at zero depth, as the developer settled for adding from the tab."
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`.
- [x] Run `python scripts/run_screenshot_tests.py` once; none of the four keys changes, so all are expected to pass.
- [x] Commit `feat(modulation): drop a chip on a Mod Matrix strip`; set this plan's Status to finished.
