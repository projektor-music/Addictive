# Round 2026-10-29, plan 4 — one modulator on one parameter more than once

Fourth of seven sequenced plans (rt-1 → … → rt-4 → … → rt-7); finished.

## Status

- **Last completed:** chapters 1 (0ab7fc7), 2 (d4b9eae) and 3 (420bdcf) — plan finished.
- **Next:** rt-5.
- **Drift:** the audio-side `Assignment` gained an `occurrence` counted in `refreshAssignments()` and `depthFor()` takes it, so a copy reads its own depth binding; the router gained `setAssignmentBipolar(index, bipolar)` so a block or row flips only its own copy.

## Settled decisions

- A parameter may hold the same modulator several times, so one copy's range can itself be modulated through its depth by another modulator (developer).
- A second copy is made only from the Mod Matrix card's "+", which then lists every modulator, including ones already on the card (developer).
- An armed drag, the Shift gesture and the on-control arc keep acting on a modulator's first assignment on that parameter (developer).
- A chip dropped on a card still adds nothing when that modulator is already there.
- One modulator holds at most `maxAssignmentsPerPair` = 4 assignments on one target.
- An assignment's occurrence is how many earlier assignments in the list share its modulator and target, and its depth target is numbered by (target, modulator, occurrence).
- Removing occurrence k removes the modulation on its depth and renumbers the later occurrences' depth modulation down by one, so nothing ends up driving the wrong copy.
- A copy after the first is named "<modulator> #<n>" (n = occurrence + 1) on its block, its popup row and its chip menu entry; block names drop to Main 11 so "Mod Wheel #2" fits the 61 px name box.
- Saved assignments onto depth targets change number, which the "presets may break between builds" convention allows.

## Files to be touched

| File | Change |
|---|---|
| `src/Modulation/ModulationTargets.h` | occurrence in the depth numbering |
| `src/Core/Parameters/DomainStateConfigs.h` | `modAssignmentLaneMax` raised |
| `src/Modulation/ModulationRouter.h/.cpp` | `addAssignment()`, occurrence queries, depth bindings, removal renumbering |
| `src/Modulation/ModulationUiState.cpp` | depth label carries the occurrence |
| `src/Modulation/Matrix/ModMatrixStripComponent.h/.cpp` | "+" lists every modulator under the cap |
| `src/Modulation/Matrix/ModMatrixBlockComponent.h/.cpp` | block bound to its occurrence |
| `src/Graphics/Units/ModulationRowComponent.h/.cpp`, `ParameterPopupComponent.cpp` | popup rows bound to their occurrence |
| `src/Modulation/ModulationChipComponent.cpp` | remove menu lists each copy |
| `src/Graphics/Configs/ConfigFactory.cpp` | `ModMatrixTextLabelStatic_BlockName` at text height 11 |
| `src/Tests/UnitTests/ModulationTargetsTests.cpp`, `ModulationRouterTests.cpp` | cases written first |
| `docs/plugin-vision.md` §4.4, §4.5 I4 | one bullet each |
| `docs/glossary.md` | "Occurrence" |
| `docs/human-documentation/` mirrors of the touched files | write-only |

## Layout spec

| Element | Box | Content |
|---|---|---|
| Block name | 61 × 18 (unchanged) | Main 11, `Text_main`; "Mod Wheel #2" is 59 px wide |

Every other Mod Matrix box is unchanged from dq-5.

---

## 1. Depth numbering by occurrence

Depth targets must tell copies of one pair apart.

- [x] `ModulationTargetsTests.cpp`, written first, category "registry and config lookups": `depthTargetFor(Lfo1, X, 2)` round-trips through `depthBaseTargetOf()`, `depthSourceOf()` and `depthOccurrenceOf()` for the first and the last real target and every occurrence 0..3; occurrence 0 and 1 of one pair give different numbers.
- [x] `ModulationTargets.h`, after `depthSourceStride`:
  ```cpp
  /** How many assignments one modulator may hold on one target. */
  static constexpr int maxAssignmentsPerPair = 4;

  /** Depth numbers per real target: one per (ModulationSourceId value, occurrence). */
  static constexpr int depthSlotsPerTarget = depthSourceStride * maxAssignmentsPerPair;
  ```
- [x] `largestDepthTargetNumber` becomes `depthTargetOffset + largestTargetNumber * depthSlotsPerTarget + depthSlotsPerTarget - 1`.
- [x] `depthTargetFor` becomes
  ```cpp
  /** The target that modulates the depth of `source`'s `occurrence`-th assignment on the real target `target`. */
  [[nodiscard]] static constexpr ModTarget depthTargetFor(const ModulationSourceId source, const ModTarget target,
                                                          const int occurrence = 0) noexcept
  {
      return (ModTarget) (depthTargetOffset + (int) target * depthSlotsPerTarget
                          + (int) source * maxAssignmentsPerPair + occurrence);
  }
  ```
- [x] `depthBaseTargetOf` divides by `depthSlotsPerTarget`; `depthSourceOf` returns `((t - depthTargetOffset) % depthSlotsPerTarget) / maxAssignmentsPerPair`; add
  ```cpp
  /** Which of its modulator's assignments on the base target a depth target scales, 0-based. */
  [[nodiscard]] static constexpr int depthOccurrenceOf(const ModTarget target) noexcept
  {
      return ((int) target - depthTargetOffset) % maxAssignmentsPerPair;
  }
  ```
- [x] `DomainStateConfigs.h`: `modAssignmentLaneMax` becomes `1048576.0f`, still float-exact; the existing `static_assert` in `ModulationTargets.h` confirms it fits.
- [x] Run `python scripts/run_unit_tests.py --filter ModulationTargetsTests` behind the rule 6 banner; it passes.
- [x] Commit `feat(modulation): depth targets numbered by occurrence`, tick, update Status.

## 2. Router: copies of one pair

The router stops collapsing a pair into one assignment when asked to add.

- [x] `ModulationRouterTests.cpp`, written first, category "state-machine transitions": `addAssignment(Lfo1, X, ...)` twice gives two assignments with occurrences 0 and 1; `assign(Lfo1, X, ...)` afterwards adjusts occurrence 0 only; a fifth `addAssignment` returns -1; removing occurrence 0 leaves the old occurrence 1 as occurrence 0 and moves an assignment that targeted `depthTargetFor(Lfo1, X, 1)` onto `depthTargetFor(Lfo1, X, 0)`; the assignment that targeted occurrence 0's depth is gone.
- [x] `ModulationRouter.h`, public, beside `assign()`:
  ```cpp
  /**
      Appends a new assignment even when `source` already drives `target`.

      @returns its index, or -1 when every slot is taken or the pair already holds ModulationTargets::maxAssignmentsPerPair.
  */
  int addAssignment(ModulationSourceId source, ModTarget target, float depth, bool bipolar);

  /** The index of `source`'s `occurrence`-th assignment onto `target`, in list order, or -1. */
  [[nodiscard]] int findAssignment(ModulationSourceId source, ModTarget target, int occurrence) const;

  /** How many earlier assignments share assignment `index`'s modulator and target, which numbers its depth target; -1 out of range. */
  [[nodiscard]] int occurrenceOf(int index) const;

  /** How many assignments `source` holds on `target`. */
  [[nodiscard]] int countAssignments(ModulationSourceId source, ModTarget target) const;
  ```
- [x] `assign()`'s contract becomes "Adds an assignment, or adjusts `source`'s first one on `target`." and `findAssignment(source, target)`'s becomes "The index of `source`'s first assignment onto `target`, or -1."; the two-argument form calls the three-argument one with 0.
- [x] `addAssignment()` shares `assign()`'s append path (strip first, lanes, count last), refusing when `countAssignments(source, target) >= ModulationTargets::maxAssignmentsPerPair`.
- [x] `bindDepthTargets()`: `slots = realBindingCount * depthSlotsPerTarget`; loop sources 1..`depthSourceStride - 1` and occurrences 0..`maxAssignmentsPerPair - 1`, slot `real * depthSlotsPerTarget + source * maxAssignmentsPerPair + occurrence`, pushing `depthTargetFor(source, boundTargets[real], occurrence)`; `indexFor()` uses the same slot formula with `depthOccurrenceOf(target)`.
- [x] `removeAssignment(index)`: read `occurrenceOf(index)` before closing the gap; replace `removeDepthAssignments(target, { removed.source })` with removing every assignment onto `depthTargetFor(source, target, k)`, then rewriting the target lane of every assignment onto `depthTargetFor(source, target, j)` for j > k to `depthTargetFor(source, target, j - 1)` through `writeAssignment()`, and the `modStripTargetLane` of any strip element holding those numbers the same way.
- [x] `removeDepthAssignments(target, sources)`: remove assignments onto every occurrence 0..`maxAssignmentsPerPair - 1` of each source.
- [x] Run `python scripts/run_unit_tests.py --filter ModulationRouterTests` behind the banner; it passes.
- [x] Commit `feat(modulation): a modulator can drive one parameter more than once`, tick, update Status.

## 3. Surfaces address one copy each

Every widget that edits an assignment names its occurrence instead of looking up the pair.

- [x] `ModulationUiState::targetLabel()`: a depth target's suffix becomes `" Depth (" + name + (occurrence > 0 ? " #" + juce::String(occurrence + 1) : "") + ")"` with `occurrence = depthOccurrenceOf(target)`.
- [x] `ModMatrixBlockComponent`: add member `const int occurrence;`, set from `router.occurrenceOf(assignmentIndex)` in the constructor; every `findAssignment(source, target)` becomes `findAssignment(source, target, occurrence)` and `depthTargetFor(source, target)` becomes `depthTargetFor(source, target, occurrence)`; the name label reads `name + (occurrence > 0 ? " #" + juce::String(occurrence + 1) : "")`.
- [x] `ModMatrixStripComponent::addableModulators()`: list each source whose `countAssignments(source.id, target) < ModulationTargets::maxAssignmentsPerPair`; the "+" menu's `onSelect` calls `router.addAssignment(source, target, 0.0f, false)`, while `itemDropped()` keeps calling `addModulator()`, which stays a no-op for a modulator already on the card.
- [x] `ModulationRowComponent`: the constructor gains `int occurrence` after `target` with `@param occurrence which of the modulator's assignments on the target this row edits, 0-based.`, a member `const int occurrence;` and `[[nodiscard]] int getOccurrence() const noexcept { return occurrence; }`; its `findAssignment` and `depthTargetFor` calls take it, and its name gets the same " #n" suffix.
- [x] `ParameterPopupComponent.cpp`: `wanted` becomes a `std::vector<std::pair<ModulationSourceId, int>>` of every assignment on the target in list order with `router.occurrenceOf(index)`, the unchanged check compares both `getSource()` and `getOccurrence()`, and each row gets its occurrence.
- [x] `ModulationChipComponent::showAssignmentMenu()`: each entry's label gains `" #" + juce::String(occurrence + 1)` when `countAssignments(source, info.target) > 1`, and its id becomes `juce::String((int) info.target) + ":" + juce::String(occurrence)`; `removeChosen()` parses the two halves around ":" and calls `findAssignment(source, target, occurrence)`.
- [x] `ConfigFactory.cpp`: `ModMatrixTextLabelStatic_BlockName`'s text height becomes 11.
- [x] Not testable beyond chapter 2: these are wiring and labels (testing rule 2).
- [x] `docs/plugin-vision.md` §4.4: add "- A card's '+' lists every modulator, so one modulator can sit on a parameter up to four times, each copy with its own depth target (developer, 2026-10-29)." and in §4.5 I4 append "; a second copy of a modulator is made from the Mod Matrix '+', and the armed drag edits the first copy (developer, 2026-10-29)".
- [x] `docs/glossary.md`: add "**Occurrence** — which copy of one modulator's assignments on one target an assignment is, counted in list order from 0; it numbers the copy's depth target."
- [x] Update the mirrors.
- [x] Commit `feat(modulation): the Mod Matrix adds a modulator a second time`, tick, update Status.
- [x] Run `python scripts/run_unit_tests.py` behind the banner; every suite passes.
