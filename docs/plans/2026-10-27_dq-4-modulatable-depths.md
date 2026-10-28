# Design quality 4 — every assignment's depth is a modulation target

Fourth of six sequenced plans (dq-1 → dq-2 → dq-3 → dq-4 → dq-5 → dq-6); finished.

## Status

- **Last completed:** chapter 3; the plan is finished.
- **Next:** dq-5.
- **Drift:** the router test halves a depth with -0.25 (a quarter of the -1..1 range), not -0.5; the amount cascade and the Mod Matrix amount field also skip depth targets; the depth sentence went to `res/manual/modulation-row.md`, where the depth entry lives; `Addictive_Tests` links with a 16 MB stack.

## Settled decisions

- Each assignment's depth is itself modulatable, from the popup row and the Mod Matrix (developer).
- A depth target belongs to the (modulator, target) pair, never to the assignment's position in the list, per "A parameter belongs to an identity".
- Only an assignment onto a real target has a modulatable depth; an assignment onto an amount or depth target keeps a plain depth, as an amount's own amount is plain.
- A depth target's own Mod Matrix amount is a plain value, as an amount target's is.
- The router resolves depths first, then amounts, then real targets.
- Removing an assignment also removes every assignment onto its depth target, as removing a target's last assignment removes its amount's.
- A depth target's label reads "<target> Depth (<modulator>)", e.g. "Cutoff Depth (LFO 1)".

## Files to be touched

| File | Change |
|---|---|
| `src/Modulation/ModulationTargets.h` | depth target numbering |
| `src/Core/Parameters/DomainStateConfigs.h` | assignment lane range widened to hold a depth number |
| `src/Modulation/ModulationRouter.h/.cpp` | depth bindings, three resolve passes, removal cascade |
| `src/Modulation/ModulationUiState.h/.cpp` | `targetLabel()` |
| `src/Graphics/Units/ModulationRowComponent.cpp` | depth field wired to its depth target |
| `src/Modulation/Matrix/ModMatrixBlockComponent.cpp`, `ModMatrixStripComponent.cpp`, `ModMatrixComponent.cpp` | depth field wired; strip names through `targetLabel()` |
| `src/Modulation/ModulationChipComponent.cpp` | remove-menu names through `targetLabel()` |
| `src/Tests/UnitTests/ModulationTargetsTests.cpp`, `ModulationRouterTests.cpp` | depth cases, written first |
| `res/manual/modulation.md` | one sentence on modulating a depth |
| `docs/plugin-vision.md` | §4.4 implementation bullet |
| `docs/glossary.md` | "depth target" |
| `docs/human-documentation/src/...` | mirrors of every touched file (write-only) |

---

## 1. Depth target numbering

Every (modulator, real target) pair gets one frozen target number above the amount targets.

- [x] `ModulationTargetsTests.cpp`, written first: `depthTargetFor()` round-trips through `depthBaseTargetOf()` and `depthSourceOf()` for the first and last real target and every source; no depth number equals an amount number; `isAmountTarget()` is false for every depth number.
- [x] `ModulationTargets.h`, after `baseTargetOf()`:
  ```cpp
  /** Where depth target numbers start; above every amount number, and frozen like them. */
  static constexpr int depthTargetOffset = 65536;

  /** Numbers per real target in the depth family: one per ModulationSourceId value. */
  static constexpr int depthSourceStride = 4;

  static_assert((int) ModulationSourceId::ModWheel < depthSourceStride, "a modulator has outgrown the depth stride");
  static_assert(largestAmountTargetNumber < depthTargetOffset, "the amount targets have grown into the depth targets' numbers");

  /** The largest depth number: the largest real target's last source. */
  static constexpr int largestDepthTargetNumber = depthTargetOffset + largestTargetNumber * depthSourceStride + depthSourceStride - 1;

  /** The target that modulates `source`'s depth on the real target `target`. */
  [[nodiscard]] static constexpr ModTarget depthTargetFor(ModulationSourceId source, ModTarget target) noexcept
  {
      return (ModTarget) (depthTargetOffset + (int) target * depthSourceStride + (int) source);
  }

  /** Whether `target` is a depth target. */
  [[nodiscard]] static constexpr bool isDepthTarget(ModTarget target) noexcept { return (int) target >= depthTargetOffset; }

  /** The real target whose assignment a depth target scales. */
  [[nodiscard]] static constexpr ModTarget depthBaseTargetOf(ModTarget target) noexcept
  {
      return (ModTarget) (((int) target - depthTargetOffset) / depthSourceStride);
  }

  /** The modulator whose assignment a depth target scales. */
  [[nodiscard]] static constexpr ModulationSourceId depthSourceOf(ModTarget target) noexcept
  {
      return (ModulationSourceId) (((int) target - depthTargetOffset) % depthSourceStride);
  }
  ```
- [x] `isAmountTarget()` becomes `(int) target >= amountTargetOffset && (int) target < depthTargetOffset`, and `baseTargetOf()` returns `depthBaseTargetOf(target)` for a depth target.
- [x] Replace the lane `static_assert` with one on `largestDepthTargetNumber`, and raise `DomainStateConfigs::modAssignmentLaneMax` from `65536.0f` to `262144.0f`.
- [x] Run `python scripts/run_unit_tests.py --filter ModulationTargets`; it passes.
- [x] Commit `feat(modulation): depth target numbering`.

## 2. The router resolves depths

Depth bindings are built once, resolved before amounts, and read by the real pass.

- [x] `ModulationRouterTests.cpp`, written first: a `FixedModulationSource` at 1.0 assigned onto `depthTargetFor(Lfo1, X)` with depth −0.5 halves X's excursion from a second source; removing the (Lfo1, X) assignment also removes the one onto its depth target; an assignment onto an amount target reads its plain depth.
- [x] `ModulationRouter.h` private members, beside the amount ones:
  ```cpp
  /** Index of the first depth binding; amount bindings sit between realBindingCount and this. */
  size_t depthBindingStart = 0;

  /** Per real binding and source, the depth binding scaling that assignment, or -1. Indexed real * depthSourceStride + source. */
  std::vector<int> depthBindingFor;

  /** Each (real binding, source) assignment's plain depth, mirrored by refreshAssignments() so a depth binding has a fixed base. */
  std::vector<std::atomic<float>> depthBases;

  /** The depth bindings at least one assignment drives. */
  std::vector<int> drivenDepthBindings;

  /** Which kind of binding one accumulate pass writes. */
  enum class Pass { Depths, Amounts, Reals };

  /** Binds a depth target for every real binding and every source, ranged -1..1. Constructor only, after bindAmountTargets(). */
  void bindDepthTargets();

  /** Whether `binding` is a depth binding. */
  [[nodiscard]] bool isDepthBinding(int binding) const noexcept { return (size_t) binding >= depthBindingStart; }

  /** The depth an assignment from `source` onto real `binding` applies for `voice`: its depth binding's resolved value when driven, else `plain`. */
  [[nodiscard]] float depthFor(int binding, ModulationSourceId source, int voice, float plain) const noexcept;
  ```
- [x] `isAmountBinding()` becomes `binding >= realBindingCount && binding < depthBindingStart`; `accumulate(bool)` becomes `accumulate(Pass)`.
- [x] `bindDepthTargets()`: sets `depthBindingStart = bindings.size()`, sizes `depthBindingFor` (−1) and `depthBases` (0) to `realBindingCount * depthSourceStride`, and for every real index and every source above `None` pushes a binding with `base = &depthBases[...]`, `displayName = bindings[real].displayName + " Depth"`, range −1..1, recording its index and pushing `depthTargetFor(source, boundTargets[real])` onto `boundTargets`.
- [x] Constructor: call `bindDepthTargets()` right after `bindAmountTargets()`, before `resolved` and the other per-binding arrays are sized.
- [x] `indexFor()`: a depth target resolves through `indexFor(depthBaseTargetOf(target))`, returns −1 unless that is a real index, and otherwise returns `depthBindingFor[real * depthSourceStride + source]`.
- [x] `refreshAssignments()`: for every assignment whose target's binding is real, store its depth into `depthBases[real * depthSourceStride + source]`; classify driven bindings into `drivenDepthBindings`, `drivenAmountBindings` or `drivenBindings`.
- [x] `advanceChunk()`: seed all three driven lists, then `accumulate(Pass::Depths)`, `finaliseRows(drivenDepthBindings)`, `accumulate(Pass::Amounts)`, `finaliseRows(drivenAmountBindings)`, `accumulate(Pass::Reals)`, `finaliseRows(drivenBindings)`; return early only when all three lists are empty.
- [x] `accumulate(Pass)`: skips bindings of another kind, and in `Pass::Reals` multiplies by `depthFor(binding, assignment.source, voice, assignment.depth)` in place of `assignment.depth`.
- [x] `amountFor()`: a depth binding returns `stripAmounts[binding]`, as an amount binding does.
- [x] `removeAssignment(index)`: after the existing cascade, when the removed target is real call `removeAllAssignmentsOn(ModulationTargets::depthTargetFor(source, target))`.
- [x] `removeAllAssignmentsOn(target)`: when `target` is real, collect the sources of its assignments first and afterwards remove every assignment onto each one's depth target.
- [x] Run `python scripts/run_unit_tests.py --filter ModulationRouter`; it passes.
- [x] Commit `feat(modulation): the router resolves modulated depths`.

## 3. Depth fields take modulation

The popup row's and the matrix block's depth fields become modulation targets, and their labels name them.

- [x] `ModulationUiState.h`:
  ```cpp
  /** What the interface calls `target`: the router's name, or "<target> Depth (<modulator>)" for a depth target. */
  [[nodiscard]] juce::String targetLabel(ModTarget target) const;
  ```
- [x] `ModulationRowComponent` constructor: when `! ModulationTargets::isAmountTarget(target) && ! ModulationTargets::isDepthTarget(target)`, call `depthField->wireModulation(state, ModulationTargets::depthTargetFor(source, target))`.
- [x] `ModMatrixBlockComponent` constructor: the same wiring on its depth field.
- [x] Every place that shows a target's name to the user (`ModMatrixStripComponent.cpp` lines building the name and the close-all question, `ModulationChipComponent.cpp` building the "Remove ..." nodes) uses `state.targetLabel(target)` instead of `router.targetName(target)`.
- [x] `res/manual/modulation.md`: in the depth entry's Beginner band add "A depth can itself be modulated: arm a modulator and drag on the depth."
- [x] `docs/plugin-vision.md` §4.4 implementation design: add "Each assignment's depth is a modulation target numbered by its (modulator, target) pair, resolved before amounts (developer, 2026-10-27)."
- [x] `docs/glossary.md`: add "Depth target — the modulation target that scales one modulator's depth on one real target."
- [x] Run `python scripts/check_comments.py` and `python scripts/run_unit_tests.py`; both pass.
- [x] Run `python scripts/run_null_tests.py`; every baseline still matches, since no saved assignment targets a depth.
- [x] Commit `feat(modulation): modulate a depth from the popup or the matrix`.
