# Mod Matrix 2 — a strip's amount is a modulation target

Second of five sequenced Mod Matrix plans (mm-1 → mm-2 → mm-3 → mm-4 → mm-5); this one is **finished**.

## Status

- **Last completed:** chapter 2; this plan is finished.
- **Next:** mm-3 is active.
- **Drift:** none; validated against `30a80d1` plus mm-1 as written.

## Settled decisions

- A strip's amount is itself a modulation target (developer, 2026-10-24).
- The amount of target X is target number `X + amountTargetOffset`, so it is as frozen as X, and the assignment lane's ceiling rises to fit.
- An amount's own amount is not a target, so the router resolves amounts before the strips they scale.
- Removing X's last assignment, or close-all on X, also removes every assignment onto X's amount (developer, 2026-10-24).
- An amount target's unmodulated value is read from a router-owned mirror the audio thread refreshes, because a strip element moves as strips come and go.
- The test-file cap stays at 58.

## Files to be touched

| File | Change |
|---|---|
| `src/Modulation/ModulationTargets.h` | `amountTargetOffset`, three helpers, the largest number, a widened assert |
| `src/Core/Parameters/DomainStateConfigs.h` | `modAssignmentLaneMax` becomes 65536 |
| `src/Modulation/ModulationRouter.h/.cpp` | amount bindings, two-pass resolve, cascade, order key |
| `src/Tests/UnitTests/ModulationTargetsTests.cpp`, `src/Tests/UnitTests/ModulationRouterTests.cpp` | five cases, one allocation-test line |
| `docs/glossary.md` | "Amount target" marked built |
| `docs/human-documentation/src/Modulation/ModulationTargets.md`, `.../ModulationRouter.md` | history lines (write-only) |

---

## 1. Amount target numbering

Every real target gets a frozen amount number above the whole real range.

- [x] **Test first** in `ModulationTargetsTests.cpp` (registry lookups, testing rule 1): "an amount target sits above every real target and maps back to its base":
  - expect `ModulationTargets::largestTargetNumber < ModulationTargets::amountTargetOffset`;
  - expect `(int) amountTargetFor(ModTarget::Osc1_Octave) == amountTargetOffset + 1`;
  - expect `isAmountTarget(amountTargetFor(ModTarget::AmpEnv_Sustain))` and `! isAmountTarget(ModTarget::AmpEnv_Sustain)`;
  - expect `baseTargetOf(amountTargetFor(ModTarget::AmpEnv_Sustain)) == ModTarget::AmpEnv_Sustain` and `baseTargetOf(ModTarget::AmpEnv_Sustain) == ModTarget::AmpEnv_Sustain`;
  - expect `(float) largestAmountTargetNumber <= DomainStateConfigs::modAssignmentLaneMax`.
- [x] `DomainStateConfigs.h`: `modAssignmentLaneMax` becomes `65536.0f`, and its doc's first sentence becomes "The widest number a lane must hold, which is the largest amount target number."
- [x] `ModulationTargets.h`, inside `ModulationTargets`, after `largestTargetNumber`:
  ```cpp
  /** Added to a target's number to name that target's Mod Matrix amount; above every real number, and frozen like them. */
  static constexpr int amountTargetOffset = 32768;

  static_assert(largestTargetNumber < amountTargetOffset, "the real targets have grown into the amount targets' numbers");

  /** The largest amount number: the largest real target's amount. */
  static constexpr int largestAmountTargetNumber = amountTargetOffset + largestTargetNumber;

  /** `target`'s amount target. */
  [[nodiscard]] static constexpr ModTarget amountTargetFor(const ModTarget target) noexcept
  {
      return (ModTarget) ((int) target + amountTargetOffset);
  }

  /** Whether `target` is an amount target rather than a real value. */
  [[nodiscard]] static constexpr bool isAmountTarget(const ModTarget target) noexcept
  {
      return (int) target >= amountTargetOffset;
  }

  /** The real target `target` scales, or `target` itself when it is real. */
  [[nodiscard]] static constexpr ModTarget baseTargetOf(const ModTarget target) noexcept
  {
      return isAmountTarget(target) ? (ModTarget) ((int) target - amountTargetOffset) : target;
  }
  ```
  - The existing lane-range `static_assert` moves below these and checks `largestAmountTargetNumber` with the message "an amount target number has outgrown the range the assignment entry declares".
- [x] Run `python scripts/run_unit_tests.py --filter ModulationTargets`.
- [x] Docs: history line in the `ModulationTargets.md` mirror: "2026-10-24: every target has an amount target at `X + amountTargetOffset`, because the developer wanted a Mod Matrix strip's amount to be modulatable and frozen numbers are what an assignment stores."
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`.
- [x] Commit `feat(modulation): frozen amount target numbers`.

## 2. The router resolves amounts

Amount targets become ordinary bindings, resolved in a first pass that the real targets then read per voice.

- [x] **Tests first** in `ModulationRouterTests.cpp` (state-machine transitions, testing rule 1), using `Fixture`:
  - "every real target has an amount target named after it": for each `t` in `getBoundTargets()` with `! isAmountTarget(t)`, expect `targetName(amountTargetFor(t)) == targetName(t) + " Amount"`.
  - "a modulated amount scales the target's depths per voice": `assign(AmpEnv, Osc1_OutputVolume, 0.5f, false)`, `shared.setValue(1.0f)`; `assign(Lfo1, amountTargetFor(Osc1_OutputVolume), -1.0f, false)`, `perVoice.setValueFor(0, 0.0f)`, `perVoice.setValueFor(1, 0.5f)`; `block()`; expect voice 0 within `1.0e-3f` of `base + 0.5` of the range and voice 1 within `1.0e-3f` of `base + 0.25` of the range, both clamped and mapped as the unipolar case does.
  - "removing a target's last assignment removes the assignments onto its amount": the two assigns above, then `removeAssignment(findAssignment(AmpEnv, Osc1_OutputVolume))`; expect `getAssignmentCount() == 0`, `findStrip(Osc1_OutputVolume) == -1` and `findStrip(amountTargetFor(Osc1_OutputVolume)) == -1`.
  - "an amount's own amount is not a target": expect `targetName((ModTarget) (2 * amountTargetOffset + 1)).isEmpty()`.
  - In "the audio-thread calls perform no heap allocation", add `fixture.router.assign(ModulationSourceId::Lfo1, ModulationTargets::amountTargetFor(ModTarget::Osc1_OutputVolume), -0.5f, false);`.
- [x] `ModulationRouter.h` private members, after `bindings`:
  ```cpp
  // How many bindings are real targets; every binding at or above this index is an amount target.
  size_t realBindingCount = 0;

  // A real binding's amount binding index, sized realBindingCount.
  std::vector<int> amountBindingFor;

  // Each real binding's strip amount, mirrored here by refreshStrips() so an amount binding has a fixed base to point at.
  // Allocated once before the amount bindings take pointers into it, and never resized.
  std::vector<std::atomic<float>> amountBases;

  // The amount bindings with at least one live assignment, resolved before drivenBindings.
  std::vector<int> drivenAmountBindings;
  ```
  - Private helpers after `amountFor()`:
    ```cpp
    /** Whether `binding` is an amount target's. */
    [[nodiscard]] bool isAmountBinding(int binding) const noexcept { return (size_t) binding >= realBindingCount; }

    /** Binds every real binding's amount target, named "<name> Amount" with a 0..1 range. Constructor only. */
    void bindAmountTargets();
    ```
  - `accumulate()` gains a parameter: `void accumulate(bool ontoAmounts) noexcept;`, documented "Adds every live, un-bypassed assignment whose target is an amount target when `ontoAmounts`, else every other, into its row."
- [x] `ModulationRouter.cpp` constructor: call `bindAmountTargets()` after the effect loop and before the "Sized from the binding table" block, and size `stripAmounts`, `stripBypassed` and the rows after it, so every per-binding array covers both kinds; `drivenAmountBindings.reserve(bindings.size());`.
- [x] `bindAmountTargets()`:
  ```cpp
  realBindingCount = bindings.size();
  amountBindingFor.assign(realBindingCount, -1);
  amountBases = std::vector<std::atomic<float>>(realBindingCount);

  for (size_t index = 0; index < realBindingCount; ++index)
  {
      amountBases[index].store(1.0f, std::memory_order_relaxed);

      TargetBinding binding;
      binding.base = &amountBases[index];
      binding.displayName = bindings[index].displayName + " Amount";
      binding.range = juce::NormalisableRange<float>(0.0f, 1.0f);

      amountBindingFor[index] = (int) bindings.size();
      boundTargets.push_back(ModulationTargets::amountTargetFor(boundTargets[index]));
      bindings.push_back(binding);
  }
  ```
- [x] `indexFor()`: an amount target resolves through its base, and an amount of an amount resolves to nothing:
  ```cpp
  if (ModulationTargets::isAmountTarget(target))
  {
      const auto base = ModulationTargets::baseTargetOf(target);

      if (ModulationTargets::isAmountTarget(base))
          return -1;

      const int real = indexFor(base);
      return real >= 0 && (size_t) real < realBindingCount ? amountBindingFor[(size_t) real] : -1;
  }
  ```
- [x] `refreshStrips()`: after filling the arrays, store `stripAmounts[index]` into `amountBases[index]` for every `index < realBindingCount`.
- [x] `refreshAssignments()`: clear `drivenAmountBindings` beside `drivenBindings`, and push a newly driven binding onto `drivenAmountBindings` when `isAmountBinding(binding)`, else onto `drivenBindings`.
- [x] `advanceChunk()` after the transport code:
  ```cpp
  if (drivenBindings.empty() && drivenAmountBindings.empty())
      return;

  for (const int binding : drivenAmountBindings)
      seedRow(binding);

  for (const int binding : drivenBindings)
      seedRow(binding);

  // Amounts first, because every real target's depth is scaled by its amount's resolved value.
  accumulate(true);
  finaliseRows(drivenAmountBindings);

  accumulate(false);
  finaliseRows(drivenBindings);
  ```
  - `accumulate(ontoAmounts)` adds `if (isAmountBinding(binding) != ontoAmounts) continue;` after the `binding < 0` skip.
- [x] `amountFor()`:
  ```cpp
  // An amount strip's own amount is a plain value, since an amount of an amount is not a target.
  if (isAmountBinding(binding))
      return stripAmounts[(size_t) binding];

  const int amount = amountBindingFor[(size_t) binding];

  if (amount >= 0 && assignmentCounts[(size_t) amount].load(std::memory_order_relaxed) > 0)
      return resolved[(size_t) amount * (size_t) rowWidth + (size_t) voice];

  return stripAmounts[(size_t) binding];
  ```
- [x] `removeAssignment()` and `removeAllAssignmentsOn()` end with the cascade, after `pruneStripIfUnassigned(target)`:
  ```cpp
  // An amount with nothing left to scale is routing that does nothing, so it goes with the strip it scaled.
  if (! ModulationTargets::isAmountTarget(target) && ! hasAssignments(target))
      removeAllAssignmentsOn(ModulationTargets::amountTargetFor(target));
  ```
  - The recursion ends after one level, because the amount target's own cascade check fails `! isAmountTarget()`.
- [x] `orderedStrips()` sorts by `(rankOf(group), (int) ModulationTargets::baseTargetOf(target), ModulationTargets::isAmountTarget(target))`, so an amount strip sits right after the strip it scales; its doc's ordering sentence gains ", with an amount strip right after the strip it scales".
- [x] The `bindingIndexForTarget` comment's "about 18,400 ints" stays true; no table grows, since amount targets resolve through their base.
- [x] Run `python scripts/run_unit_tests.py --filter ModulationRouter`, then `python scripts/run_unit_tests.py`.
- [x] Run `python scripts/run_null_tests.py` (every case must pass unchanged) and `python scripts/run_benchmark.py --compare` (report only).
- [x] Docs:
  - `docs/glossary.md`, "Amount target": `*(modulation, designed 2026-10-24)*` becomes `*(modulation, built 2026-10-24)*`.
  - History line in the `ModulationRouter.md` mirror: "2026-10-24: amount targets resolve in a first pass and scale their strip's depths per voice, because the developer made the strip amount modulatable against the recommended plain value."
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`.
- [x] Commit `feat(modulation): a strip's amount is a modulation target`; set this plan's Status to finished and mm-3's to active.
