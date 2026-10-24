# Mod Matrix 1 — strip state in the router

First of five sequenced Mod Matrix plans (mm-1 → mm-2 → mm-3 → mm-4 → mm-5) cut from vision §4.4 "Implementation design"; this one is **finished**.

## Status

- **Last completed:** chapter 2; this plan is finished.
- **Next:** mm-2 is active.
- **Drift:** none; validated against `30a80d1`.

## Settled decisions

- A strip's bypass and global amount live in a new variable-length domain-state entry, one element per modulated target, saved like the assignments (developer, 2026-10-24).
- The amount multiplies every depth on the strip (0–100 %), and the bypass mutes the strip without touching each assignment's own enabled flag.
- A strip element exists exactly while its target has at least one assignment: `assign()` creates it at 100 % and live, and removing the target's last assignment drops it.
- A modulated target with no strip element, which only an older preset produces, reads as 100 % and live, and the first strip edit creates its element.
- Strips are ordered by their earliest modulator in bar order, then by target number, and each strip lists its assignments in bar order (developer, 2026-10-24).
- A modulation-dock preset neither saves nor loads the strip entry, exactly as it treats the assignments.
- The test-file cap stays at 58: every new case goes into `ModulationRouterTests.cpp`.

## Files to be touched

| File | Change |
|---|---|
| `src/Core/Parameters/DomainStateConfigs.h` | `modStripID`, four lane constants, the entry declaration |
| `src/Modulation/ModulationRouter.h/.cpp` | strip state, strip API, ordering, chunk loop split into helpers |
| `src/PluginEditor.cpp` | modulation preset target excludes `modStripID` |
| `src/Tests/UnitTests/ModulationRouterTests.cpp` | six cases, one allocation-test line |
| `docs/glossary.md` | "Strip entry" marked built |
| `docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md`, `.../src/Modulation/ModulationRouter.md` | history lines (write-only) |

---

## 1. The strip entry, its lifecycle and its effect on the sound

The router gains a per-target amount and bypass, kept in step with the assignment list.

- [x] **Tests first** in `ModulationRouterTests.cpp` (state-machine transitions and serialization-adjacent logic, testing rule 1; no new file), each using the existing `Fixture`:
  - "a target's first assignment creates its strip, and its last removal drops it": `assign(AmpEnv, Osc1_OutputVolume, 0.5f, false)`; expect `findStrip(Osc1_OutputVolume) >= 0`, `getStrip(...).amount == 1.0f`, `! getStrip(...).bypassed`; `assign(Lfo1, Osc1_OutputVolume, 0.2f, false)`; remove the AmpEnv one; expect the strip still found; remove the Lfo1 one; expect `findStrip(...) == -1`.
  - "a strip's amount scales every depth on it": `assign(AmpEnv, Osc1_OutputVolume, 0.5f, false)`, `shared.setValue(1.0f)`, `setStripAmount(Osc1_OutputVolume, 0.5f)`, `block()`; expect `read(target)` within `1.0e-3f` of `range.convertFrom0to1(jlimit(0, 1, range.convertTo0to1(base) + 0.25f))`.
  - "a bypassed strip reads its base and keeps its assignments enabled": as above at amount 1, `setStripBypassed(target, true)`, `block()`; expect `read(target)` within `1.0e-4f` of `base`, and `getAssignment(findAssignment(AmpEnv, target)).enabled`.
  - "a strip setter on an unassigned target does nothing": `setStripAmount(Osc1_Cent, 0.3f)`; expect `findStrip(Osc1_Cent) == -1`.
  - In "the audio-thread calls perform no heap allocation", after the two `assign` calls add `fixture.router.setStripAmount(ModTarget::Osc1_OutputVolume, 0.5f);`.
- [x] `DomainStateConfigs.h`, directly after `modAssignmentLaneMax`:
  ```cpp
  /**
      The Mod Matrix strips: one element per modulated target, holding that target's amount and bypass.

      A contiguous prefix like the assignments, and an element exists exactly while its target has an assignment.
  */
  static inline juce::String modStripID = "modStrips";

  /** How many floats one strip is: its target, its amount and its bypass. */
  static constexpr int modStripLaneCount = 3;

  /** The lane holding which value the strip belongs to, as a ModTarget number. */
  static constexpr int modStripTargetLane = 0;

  /** The lane holding the strip's amount, 0..1, which multiplies every depth on it. */
  static constexpr int modStripAmountLane = 1;

  /** The lane holding whether the strip is bypassed: 0 live, 1 bypassed. */
  static constexpr int modStripBypassLane = 2;
  ```
- [x] `DomainStateConfigs::createEntryDeclarations()`:
  - Beside the other generators: `const DefaultGenerator stripDefault = [](int, const int lane) { return lane == modStripAmountLane ? 1.0f : 0.0f; };` with the comment "The amount lane defaults to full, so a reset strip and a double-clicked amount field both read 100 %."
  - Directly after the `modAssignmentID` declaration: `{ ParameterScope::Modulation, modStripID, Kind::Float, Constants::maxModulationAssignments, modStripLaneCount, -modAssignmentLaneMax, modAssignmentLaneMax, stripDefault, 0 },`, commented "As wide as the assignments' range because its target lane holds a target number, and it never holds more strips than there are assignments."
- [x] `ModulationRouter.h`, public, after `getBoundTargets()`:
  ```cpp
  /** One modulated target's Mod Matrix strip; the defaults are what a target with no strip element reads as. */
  struct StripInfo
  {
      ModTarget target = ModTarget::None;
      float amount = 1.0f;
      bool bypassed = false;
  };

  /** `target`'s strip, or the defaults for a target with no strip element. */
  [[nodiscard]] StripInfo getStrip(ModTarget target) const;

  /** The strip element holding `target`, or -1. */
  [[nodiscard]] int findStrip(ModTarget target) const;

  /**
      Sets `target`'s strip amount, clamped to 0..1, creating its element first when an older preset left none.

      Does nothing for a target with no assignment.
  */
  void setStripAmount(ModTarget target, float amount);

  /** Bypasses or restores `target`'s strip, with the same creation rule and no-op as setStripAmount(). */
  void setStripBypassed(ModTarget target, bool bypassed);

  /** Whether any assignment drives `target`. */
  [[nodiscard]] bool hasAssignments(ModTarget target) const;
  ```
- [x] `ModulationRouter.h`, private, after `writeAssignment()`:
  ```cpp
  /** Re-reads the strip entry into the per-binding amount and bypass arrays. Audio thread. */
  void refreshStrips() noexcept;

  /** Seeds `binding`'s row with its base in normalised space. Audio thread. */
  void seedRow(int binding) noexcept;

  /** Adds every live, un-bypassed assignment into its target's row, scaled by amountFor(). Audio thread. */
  void accumulate() noexcept;

  /** Clamps, maps back to plain units, quantises a discrete target and publishes, for every binding in `driven`. Audio thread. */
  void finaliseRows(const std::vector<int>& driven) noexcept;

  /** What `binding`'s depths are multiplied by for `voice`. Audio thread. */
  [[nodiscard]] float amountFor(int binding, int voice) const noexcept;

  /** Removes the assignment at `index` and closes the gap, leaving every strip alone. Message thread. */
  void removeAssignmentRaw(int index);

  /** Drops `target`'s strip once nothing is assigned to it. Message thread. */
  void pruneStripIfUnassigned(ModTarget target);

  /** Appends a strip for `target` at full amount and live; does nothing when the entry is full. Message thread. */
  void appendStrip(ModTarget target);

  /** Removes the strip element at `index`, closing the gap. Message thread. */
  void removeStripAt(int index);
  ```
  - Members after `assignmentEntry`: `DomainStateRegistry::Handle stripEntry;`.
  - Members after `drivenBindings`, commented "Per binding, written and read only on the audio thread, sized once at construction.": `std::vector<float> stripAmounts;` and `std::vector<std::uint8_t> stripBypassed;`.
  - Member after `assignmentVersion`: `std::uint32_t stripVersion = 0;`.
  - The class doc's threading line becomes "the constructor, prepare(), addSource() and the assignment and strip calls are message thread".
- [x] `ModulationRouter.cpp` constructor: resolve `stripEntry` from `DomainStateConfigs::modStripID` beside `assignmentEntry`, throwing `"ModulationRouter: the modulation strip entry does not exist"` when invalid; after `published` is sized, `stripAmounts.assign(bindings.size(), 1.0f);` and `stripBypassed.assign(bindings.size(), 0);`.
- [x] `beginBlock()` reads both versions, returns early only when both match, then calls `refreshStrips()` before `refreshAssignments()`:
  ```cpp
  const auto version = domainState.getVersion(assignmentEntry);
  const auto strips = domainState.getVersion(stripEntry);

  if (hasReadAssignments && version == assignmentVersion && strips == stripVersion)
      return;

  assignmentVersion = version;
  stripVersion = strips;
  hasReadAssignments = true;

  refreshStrips();
  refreshAssignments();
  ```
- [x] `refreshStrips()` fills `stripAmounts` with 1 and `stripBypassed` with 0, then for each of the entry's `getActiveCount()` elements (clamped to `maxModulationAssignments`) resolves `indexFor()` of its rounded target lane and, when non-negative, stores `jlimit(0, 1, amount lane)` and `bypass lane > 0.5f`.
- [x] `refreshAssignments()`: after the `binding < 0 || sourceFor(...) == nullptr` skip, add `if (stripBypassed[(size_t) binding] != 0) continue;`, so a bypassed strip's target counts as undriven and every consumer reads its base.
- [x] `advanceChunk()` keeps the source and transport code, then becomes:
  ```cpp
  if (drivenBindings.empty())
      return;

  for (const int binding : drivenBindings)
      seedRow(binding);

  accumulate();
  finaliseRows(drivenBindings);
  ```
  - `seedRow()` is today's seeding loop body for one binding, with its comment.
  - `accumulate()` is today's assignment loop, with `if (stripBypassed[(size_t) binding] != 0) continue;` after the `binding < 0` skip, and both branches adding `(assignment.depth * amountFor(binding, voice)) * shaped` per voice; the shared branch computes `shaped` once and the product per voice.
  - The comment on the multiplication: "Depth times amount first, so an amount of exactly one leaves every product bit-identical to the unscaled one."
  - `finaliseRows()` is today's final loop over `driven`, with its comments.
  - `amountFor()` returns `stripAmounts[(size_t) binding]` and ignores `voice`, which mm-2 uses.
- [x] Message-thread strip calls in `ModulationRouter.cpp`:
  - `findStrip()` scans the strip entry's active elements for a rounded target lane equal to `(int) target`.
  - `getStrip()` returns `{ target }` when `findStrip()` is -1, else the element's amount clamped to 0..1 and `bypass lane > 0.5f`.
  - `setStripAmount()` / `setStripBypassed()`: return when `! hasAssignments(target)`; `appendStrip(target)` when `findStrip()` is -1; write the one lane (amount clamped to 0..1, bypass as 0 or 1).
  - `hasAssignments()` scans the assignments for the target lane.
  - `appendStrip()` writes the three lanes (`target`, `1.0f`, `0.0f`) and then raises the active count, the same lanes-first order `assign()` uses.
  - `removeStripAt()` lowers the count first, shuffles every lane down, and clears the vacated tail, the same order `removeAssignment()` uses.
  - `pruneStripIfUnassigned()` calls `removeStripAt(findStrip(target))` when `! hasAssignments(target)` and the strip exists.
- [x] `assign()`: in the new-pair branch, before `writeAssignment(count, ...)`, add `if (findStrip(target) < 0) appendStrip(target);` with the comment "The strip first, so the audio thread never sees an assignment whose strip is still being written."
- [x] `removeAssignment()` becomes: out-of-range return; `const auto target = getAssignment(index).target;`; `removeAssignmentRaw(index);`; `pruneStripIfUnassigned(target);` — and today's body moves verbatim into `removeAssignmentRaw()`.
- [x] `PluginEditor.cpp`: the modulation preset target's exclusion list becomes `juce::StringArray { DomainStateConfigs::modAssignmentID, DomainStateConfigs::modStripID }`.
- [x] Run `python scripts/run_unit_tests.py --filter ModulationRouter`, then `python scripts/run_unit_tests.py`.
- [x] Run `python scripts/run_null_tests.py` (every case must pass unchanged, since an amount of one is bit-identical) and `python scripts/run_benchmark.py --compare` (report only).
- [x] Docs:
  - `docs/glossary.md`, "Strip entry": `*(modulation, designed 2026-10-24)*` becomes `*(modulation, built 2026-10-24)*`.
  - History line in the `DomainStateConfigs.md` mirror: "2026-10-24: `modStrips` holds each modulated target's Mod Matrix amount and bypass, because the developer wanted per-parameter state beside the assignments rather than derived from them."
  - History line in the `ModulationRouter.md` mirror: "2026-10-24: the router keeps a strip per modulated target, scales every depth by its amount and mutes it when bypassed, as the developer settled for the Mod Matrix tab."
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`.
- [x] Commit `feat(modulation): per-target strip amount and bypass in the router`.

## 2. Close-all and strip order

The tab needs one call that empties a strip and one that lists strips in display order.

- [x] **Tests first** in `ModulationRouterTests.cpp` (state-machine transitions, testing rule 1):
  - "removeAllAssignmentsOn removes only that target's assignments and its strip": assign AmpEnv and Lfo1 onto `Osc1_OutputVolume` and AmpEnv onto `Osc1_Cent`; `removeAllAssignmentsOn(Osc1_OutputVolume)`; expect `getAssignmentCount() == 1`, `findStrip(Osc1_OutputVolume) == -1`, `findStrip(Osc1_Cent) >= 0`.
  - "strips order by their earliest modulator in bar order, then by target number": with `barOrder { AmpEnv, Lfo1, ModWheel }`, assign Lfo1 → `Osc1_Octave`, AmpEnv → `AmpEnv_Sustain`, Lfo1 → `Osc1_Cent`, AmpEnv → `Osc1_Cent`; expect `orderedStrips(barOrder)` targets `{ Osc1_Cent, AmpEnv_Sustain, Osc1_Octave }`, groups `{ AmpEnv, AmpEnv, Lfo1 }`, `Osc1_Cent`'s two indices resolving to sources `{ AmpEnv, Lfo1 }`, and every `stripElement` equal to `findStrip()` of its target.
- [x] `ModulationRouter.h`, public, after `hasAssignments()`:
  ```cpp
  /** One strip in display order: its target, the modulator it is grouped under, its assignments in bar order and its strip element. */
  struct OrderedStrip
  {
      ModTarget target = ModTarget::None;
      ModulationSourceId group = ModulationSourceId::None;
      std::vector<int> assignmentIndices;
      int stripElement = -1;

      bool operator==(const OrderedStrip&) const = default;
  };

  /** Removes every assignment onto `target`, then its strip. */
  void removeAllAssignmentsOn(ModTarget target);

  /**
      Every modulated target as a strip, in the Mod Matrix tab's order.

      A strip is grouped under the earliest of its modulators in `barOrder`, groups follow `barOrder`, strips in a group
      follow target number, and a modulator missing from `barOrder` ranks after every listed one by its id.

      @param barOrder the compact bar's modulators, left to right.
  */
  [[nodiscard]] std::vector<OrderedStrip> orderedStrips(const std::vector<ModulationSourceId>& barOrder) const;
  ```
- [x] `removeAllAssignmentsOn()`: walk indices from `getAssignmentCount() - 1` down to 0, calling `removeAssignmentRaw()` on each whose target matches, then `pruneStripIfUnassigned(target)`.
- [x] `orderedStrips()`:
  - A `rankOf(source)` lambda answers the source's index in `barOrder`, else `(int) barOrder.size() + (int) source`.
  - One pass over the assignments collects a strip per distinct target, appending each index; a linear search over the strips found so far is enough for 128 assignments.
  - Each strip's indices are sorted by `(rankOf(source), index)`; `group` is its first index's source; `stripElement` is `findStrip(target)`.
  - The strips are `std::stable_sort`ed by `(rankOf(group), (int) target)`.
  - `<algorithm>` is already included.
- [x] Run `python scripts/run_unit_tests.py --filter ModulationRouter`, then `python scripts/run_unit_tests.py`.
- [x] Docs: extend the `ModulationRouter.md` mirror's 2026-10-24 line with "and lists strips grouped by their earliest modulator in bar order, as the developer chose over signal-chain order."
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`.
- [x] Commit `feat(modulation): close-all and Mod Matrix strip order`; set this plan's Status to finished and mm-2's to active.
