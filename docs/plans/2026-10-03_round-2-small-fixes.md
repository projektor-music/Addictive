# Round 2 — Four small fixes

Four independent fixes from the 2026-10-03 testing notes: whole-number grid steps, the glide Always mode,
the output section's downscale, and the tab area's stale scrollbar.

## Status

- Last completed: chapter 4 (the plan is finished).
- Next: round-3, `2026-10-03_round-3-keyboard-layout.md`.
- Drift: none known.

## Decisions

- Every `Kind::Int` domain-state entry edited through `DomainStateEditableParameter` stores whole numbers, not only the LFO grid.
- Glide overlap defaults to **Overlap** (the developer's call).
- Always glides from the last note played even after it has finished sounding.
- The output section keeps its authored size at every editor width; its flexible siblings absorb the difference.

## Files to be touched

| File | Change |
|---|---|
| `src/Core/Parameters/DomainStateEditableParameter.cpp` | Int entries step by one |
| `src/Core/Parameters/DomainStateConfigs.h` | Overlap default, its doc line |
| `src/Generate/Overtone/OvertoneEngine.h` / `.cpp` | `glideOrigin()` |
| `src/Graphics/Components/LayoutParticipant.h` | `followsEditorScale()` |
| `src/Graphics/Components/BaseComponent.cpp` / `.h` | `layoutRow()` honours it |
| `src/Graphics/Units/OutputSectionComponent.h` | Opts out |
| `src/Graphics/Components/Viewport/ViewportVerticalComponent.h` / `.cpp` | Re-sync after relayout, a test getter |
| `src/Tests/UnitTests/DomainStateRegistryTests.cpp`, `OvertoneEnginePitchTests.cpp`, `ViewportVerticalTests.cpp` | One case each |
| `docs/plugin-vision.md`, `docs/human-documentation/` | Glide default, stale text |

## 1. Whole-number grid steps

The LFO's Grid X/Y labels drag through fractional values although both entries are `Kind::Int`, because the adapter writes whatever the drag computes.

- [x] Write the test first in `DomainStateRegistryTests.cpp` (rule 1: a reported bug): an adapter over `lfo1GridX` given `setValueNotifyingHost(convertTo0to1(16.4f))` leaves `registry.get(handle, 0) == 16.0f`.
- [x] In `DomainStateEditableParameter::getNormalisableRange()`, return `{ range.getStart(), range.getEnd(), 1.0f }` when `registry.getKind(handle) == DomainStateRegistry::Kind::Int`, and the current two-argument range otherwise.
- [x] In `setValueNotifyingHost()`, write `range.snapToLegalValue(range.convertFrom0to1(normalised))` where `range` is `getNormalisableRange()`.
- [x] Run the unit tests; commit `fix(parameters): integer domain-state entries step by whole numbers`; tick; update Status.

## 2. Glide Always

Always never glides after a release has finished, because `glideStartPitch()` refuses a voice that is no longer active; the developer also wants Overlap as the default.

- [x] Declare in `OvertoneEngine.h`, public beside `glideRatePerSample()`:

```cpp
    /**
        The pitch a new note glides from, or std::nullopt when it does not glide.

        Always glides from the previous note even after it has finished sounding; Overlap only when a
        key was held as the new note arrived.

        @param glideOn         whether the glide time is above zero and a previous note exists.
        @param overlapOnly     whether the glide-overlap switch reads Overlap.
        @param overHeldKey     whether another key was held when this note arrived.
        @param previousActive  whether the previous note's voice is still sounding.
        @param previousPitch   that voice's current, possibly mid-glide, pitch.
        @param previousNote    that voice's MIDI note, used once it has stopped sounding.
    */
    [[nodiscard]] static std::optional<double> glideOrigin(bool glideOn, bool overlapOnly, bool overHeldKey,
                                                           bool previousActive, double previousPitch,
                                                           int previousNote) noexcept;
```

- [x] Write the test first in `OvertoneEnginePitchTests.cpp` (rule 1: a reported bug): `glideOrigin(true, false, false, false, 64.0, 64)` is `64.0`; `glideOrigin(true, true, false, true, 64.0, 64)` is empty; `glideOrigin(true, true, true, true, 63.5, 64)` is `63.5`; `glideOrigin(false, false, true, true, 64.0, 64)` is empty.
- [x] Implement it: empty when `! glideOn` or `overlapOnly && ! overHeldKey`, else `previousActive ? previousPitch : (double) previousNote`.
- [x] Rewrite `glideStartPitch()` to compute `glideOn` (glide time above zero and `lastStartedVoice` in range) and return `glideOrigin(...)` from the `lastStartedVoice` slot.
- [x] In `DomainStateConfigs.h`, give `glideOverlapID` the `alwaysTrue` default instead of `alwaysFalse`.
- [x] Update `docs/plugin-vision.md` §4.7's glide-overlap bullet to say Overlap is the default and Always glides from the last note even after it ends.
- [x] Run the unit tests and the null tests; commit `fix(engine): Always glides from a finished note, and Overlap is the default`; tick; update Status.

## 3. The output section does not downscale

`BaseComponent::layoutRow()` renders every fixed-axis child at the editor-wide step, so a narrow window shrinks the output section along with the tuning panel.

- [x] Add to `LayoutParticipant`, below `getFixedHeight()`:

```cpp
    /** Whether layoutRow() renders this at the editor-wide downscale step; false keeps its authored size. */
    [[nodiscard]] virtual bool followsEditorScale() const { return true; }
```

- [x] In `BaseComponent::layoutRow()`, compute each child's step as `(hasFixedAxis && child->followsEditorScale()) ? globalStep : 1.0f`, and add one sentence to the header's contract naming the opt-out.
- [x] In `OutputSectionComponent.h` add `[[nodiscard]] bool followsEditorScale() const override { return false; }` with the doc line `/** Always false: the output module keeps its authored size at every editor width. */`.
- [x] Not testable (rule 2); commit `feat(layout): the output section keeps its size when the editor narrows`; tick; update Status.

## 4. The tab area's scrollbar after a shrink

Shrinking the editor resizes the viewport first, whose `syncOverlayBar()` still sees the taller old content and shows the bar; `layOutContent()` then shrinks the content without re-syncing.

- [x] Add to `ViewportVerticalComponent.h`, public: `/** Whether the overlay scrollbar is currently shown. */ [[nodiscard]] bool isOverlayBarShown() const noexcept { return overlayBar.isVisible(); }`.
- [x] Write the test first in `ViewportVerticalTests.cpp` (rule 1: a reported bug): bounds 200×600 and `layOutContent(400)`, then bounds 200×500 and `layOutContent(400)`; `expect(! viewport.isOverlayBarShown())`.
- [x] In `layOutContent()`, call `syncOverlayBar()` after `content->setSize(...)`.
- [x] Run the unit tests; commit `fix(layout): the tab area's scrollbar hides when the content fits after a shrink`; tick; update Status.
- [x] Update every `docs/human-documentation/` file mirroring a source file this plan changed.
