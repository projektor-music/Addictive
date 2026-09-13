# Modulation set, plan 6 — The per-parameter modulator list, and modulated renders

The set runs 1 drawable curve → 2 substrate → 3 consumer rewiring → 4 LFO modulator → 5 assignment UI
→ **6 popup and null coverage**. Plans 1 to 5 are finished.

The precise editor — where a depth is typed, a polarity flipped and an assignment removed — and the
regression cover that keeps a modulated render reproducible.

---

## Status

- **Position in the set:** plan 6 of 6, next up; plans 1 to 5 are finished.
- **Last completed:** Chapter 5 — every chapter is done bar chapter 3's baseline approval.
- **Next:** nothing, except the developer listening to the four renders and approving them.
- **Drift:** plan 1 made `TextLabelDraggableComponent` bind a **borrowed** `EditableParameter&`, so an
  owner building one now holds the adapter itself, declared before the field. Re-validate the rest
  against `src/` before starting.
- **Drift (from plan 4, 2026-09-13):** the LFO exists. Its config key enumerator is
  `ConfigKeys::Lfo` (not `LfoComponent`), its timing vocabulary is scoped as `LfoTiming::`, and
  `ModulatorAccent_AmpEnv` / `ModulatorAccent_Lfo` are declared and registered. `LfoComponent`'s rate
  field is REBUILT when the timebase crosses the Hertz boundary, so a mixin implemented on it must
  survive that rebuild rather than being wired once. The router still does not bind `Lfo1_Rate` or
  `Lfo1_Timebase`, and `LfoOscillator` still reads both directly -- binding them is this plan's job
  and the source has to be rewired onto the router in the same step, or the target will resolve to
  something nothing consults.

- **Drift (from plan 5, 2026-09-13):** the assignment UI exists. `Modulatable` is the mixin
  (`wireModulation(state, target)`, opt-in, in `Modulation/`), `ModulationUiState` holds the armed and
  focused modulator plus the source list and the watcher, and `ModulationRouter` gained
  `AssignmentInfo`, `getAssignment()`, `baseNormalised()` and `publishedNormalised()` -- the row shape
  the popup's modulator list needs is already there. `ModulationGestureTests.cpp` exists and is where
  a gesture case belongs. `DomainStateWatcher::watchTick()` is the entry-less registration kind. The
  router now binds `Lfo1_Rate` and `Lfo1_Timebase`, and `LfoOscillator` reads both through it, so a
  null fixture that modulates the LFO's own rate is possible. Three things are deliberately NOT wired
  and are free for this plan or a later one: the three `AmpEnv_*Tension` targets (no controls on the
  card), the 25 insert parameter targets (no controls exist), and `Lfo1_Timebase` (its control is a
  `MenuDropdownComponent`, which is not a `Modulatable` family).
- **Drift (found while implementing):** `DomainStateWatcher` is now RE-ENTRANCY SAFE -- a callback
  may register and remove watches, including its own. The popup's rebuild runs inside the assignment
  entry's own callback and destroys rows that unwatch in their destructors, which the old contract
  forbade; the poll now walks by index over the count it started with, empties a dropped watch in
  place, compacts afterwards, and fires off a stack copy.
- **Drift (found while implementing):** `DomainStateEditableParameter` gained a LANE and a
  `setDisplayRange()`, because the depth field edits one lane of a strided entry whose single
  declared range is as wide as the largest target number. `ModulationRouter` gained
  `nativeDepthText()` and `getDomainStateRegistry()`, and its `TargetBinding` now keeps the
  parameter pointer -- a span in semitones is the one thing a range alone cannot produce.
- **Drift (found while implementing):** the two depth readings are switched by a click on the row's
  own background rather than on a unit label; the depth field's own clicks are all spent already
  (drag adjusts, double-click resets, right-click raises).
- **Drift (found while implementing):** chapter 3's "then edit it" cannot work -- a multi-element
  domain-state entry serializes as a base64 blob, so the assignment list is unreachable from a text
  editor. `NullTestRunner::writeFixturePreset()` takes a recipe name instead and drives the same
  public calls the interface does; `run_null_tests.py` gained `--recipe`. The runner also gained a
  `notes` array, since `TestCase` had one note and chapter 3 asks for a chord.
- **Open question for the developer:** the four baselines are unapproved. They render and the four
  `.new.wav` files were written with `--details`; approving one without listening is what chapter 3
  explicitly forbids.

---

## Files to be touched

| File | What happens |
|---|---|
| `src/Graphics/Units/ParameterPopupComponent.h/.cpp` | Gains the modulator list below the value row. |
| `src/Graphics/Units/ModulationRowComponent.h/.cpp` | New — one assignment's row. |
| `src/Graphics/Configs/Components/ModulationRowConfig.h` | New. |
| `src/Graphics/Configs/ConfigKeys.h`, `ConfigFactory.h/.cpp` | The row's keys and config. |
| `src/Modulation/Modulatable.h/.cpp` | Hands its target to the popup it raises. |
| `src/Tests/UnitTests/ParameterPopupModulationTests.cpp` | New. |
| `tests/audio/modulation_tests.json`, `tests/audio/baselines/**` | New fixtures and baselines. |
| `tests/presets/**` | Two new fixture presets. |
| `docs/**` | Updated. |

---

## Chapter 1 — `ModulationRowComponent`

One assignment, edited precisely.

- [x] Create `src/Graphics/Units/ModulationRowComponent.h/.cpp`:

```cpp
/**
    One assignment's row inside the parameter popup: whose it is, how deep, which way, and a way out.

    **The precise editor to the armed drag's fast path.** The drag sets a depth by feel and the row
    sets it by number, and both write the same assignment through the same router call -- so the two
    surfaces cannot disagree about what an assignment is.

    Its left edge carries the source's type accent, which is what identifies the modulator here the
    same way the chip and the arc do.

    **Removal lives here and only here.** No gesture on a control removes an assignment: Shift never
    does, and a depth dragged to exactly zero is a legitimate state that stays. This row's delete icon
    is the one way, which is what makes accidental removal impossible from a mistimed modifier.

    Threading: message thread only.

    Ownership & lifetime: owned by the popup, and destroyed with it. It holds the router by reference
    and must not outlive it.
*/
class ModulationRowComponent  : public BaseComponent
{
public:
    /**
        Builds the row for one assignment.

        @param key         which ModulationRow style to draw with.
        @param state       supplies the router and the accent colours. Must outlive this.
        @param source      which modulator this row edits.
        @param target      which value the assignment drives.
    */
    ModulationRowComponent(ConfigKeys::ModulationRowType key, ModulationUiState& state,
                           ModulationSourceId source, ModTarget target);

    ~ModulationRowComponent() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    /** Whether this row's delete icon is hidden, which a protected assignment sets. */
    void setRemovable(bool canRemove);

private:
    /** Re-reads the assignment and pushes it into the three controls. What the watch fires. */
    void reloadFromState();

    ModulationUiState& state;
    ModulationSourceId source;
    ModTarget target;

    std::unique_ptr<TextLabelStaticComponent> sourceName;
    std::unique_ptr<TextLabelDraggableComponent> depthField;
    std::unique_ptr<ButtonTextComponent> bipolarToggle;
    std::unique_ptr<ButtonIconComponent> removeButton;
};
```

- [x] Bind `depthField` through an editable over the assignment's depth lane, so typing a depth and dragging one go through the same write.
- [x] Give the depth field two readings, switched by the row's own click on its unit: depth as a percentage of the target's range, and depth in the target's native units.
- [x] Make the native reading format through the target's own parameter, so a pitch depth reads in semitones without this class knowing what a semitone is.
- [x] Register the assignment entry's watch so an armed drag elsewhere updates an open row live.
- [x] Add the row's colour keys and config, and register both.
- [x] Commit.

---

## Chapter 2 — The popup grows a list

The section the popup's layout was built to accept.

- [x] Add to `ParameterPopupComponent` a `ModTarget` supplied at construction, defaulting to `ModTarget::None` so a popup raised over an unwired control is unchanged.
- [x] Add `std::vector<std::unique_ptr<ModulationRowComponent>> modulationRows;` and build one row per live assignment on that target.
- [x] Lay the rows out **below** the existing value row and grow the popup's height by their total, leaving the value row exactly where it is — the standing consequence recorded when right-click was spent on this popup.
- [x] Add a header line above the rows reading the assignment count, hidden entirely when there are none, so an unmodulated control's popup looks exactly as it does today.
- [x] Make `Modulatable::raiseParameterPopup`'s call site pass its wired target.
- [x] Rebuild the row list on the assignment entry's watch, so removing the last one collapses the popup rather than leaving a gap.
- [x] Make a row's accent-strip click focus that modulator, which is the popup's contribution to focus.
- [x] Write `ParameterPopupModulationTests.cpp` covering: a popup over an unmodulated target has no rows and its value row sits at the same Y as before; two assignments produce two rows; removing one rebuilds the list; a protected row shows no delete icon.
- [x] Run `python scripts/run_unit_tests.py`.
- [x] Commit.

---

## Chapter 3 — Modulated renders

A flaw in the assign-then-serialize-then-render path has to surface here rather than in V1.

- [x] Add a `nulltest` runner option that calls `TempoSource::setFixedTransport` before rendering, reading its three values from the test case's JSON.
- [x] Default it to 120 BPM, ppq 0 and playing, so an existing fixture that names nothing renders as it does today.
- [x] Author `tests/presets/modulation_lfo_free.xml` via `--write-default-preset --recipe lfo_free`. **Hand-editing it is impossible:** the assignment list is a multi-element entry and serializes as base64, so the recipe applies the assignment through the router's own `assign()` and then serializes.
- [x] Author `tests/presets/modulation_lfo_transport.xml` the same way, via `--recipe lfo_transport`.
- [x] Create `tests/audio/modulation_tests.json` with four cases: the free-running preset, the transport-locked preset, a two-note chord on the free-running preset, and the transport-locked preset rendered from ppq 2.0.
- [ ] **BLOCKED — the developer's step.** All four render and were written to `tests/audio/baselines/*.new.wav` with `--details`; approving a baseline nobody has listened to is the one thing this checkbox forbids. Run `python scripts/run_null_tests.py tests/audio/modulation_tests.json --approve <0..3>` after listening.
- [x] Re-run the two existing fixture files unapproved and confirm they still pass untouched.
- [x] Commit the fixtures and baselines separately from the runner change.

---

## Chapter 4 — Reproducibility guards

The properties the baselines depend on are asserted directly, not inferred from a passing render.

- [x] Add a `ModulationRouterTests` case: the same assignment set rendered twice from `reset()` produces identical values, sample for sample.
- [x] Add a case asserting a render is identical at `modulationChunkSamples` of 1, 32 and 512, which is what makes a baseline valid across hosts.
- [x] Add an `LfoOscillatorTests` case asserting `Transport` mode's phase depends only on `ppqPosition` and the division, never on how many chunks preceded it.
- [x] Run `python scripts/run_unit_tests.py` in full.
- [x] Run `python scripts/run_pluginval.py`.
- [x] Commit.

---

## Chapter 5 — Documentation and one visual check

- [x] Write `docs/human-documentation/src/Graphics/Units/ModulationRowComponent.md`, recording that removal lives only here and why no gesture removes an assignment.
- [x] Update `docs/human-documentation/src/Graphics/Units/ParameterPopupComponent.md`: the modulator list has arrived, and the value row's position was preserved as promised.
- [x] Update `docs/structure.md`.
- [x] Append to `docs/conventions.md`: an assignment is removed only from the parameter popup's row, and a depth of exactly zero is a state rather than a removal.
- [x] Update `docs/plugin-vision.md` §21 item 7: the demo's modulation slice is built, naming what shipped and that the §4.4 Mod-Matrix tab remains deferred to V1.
- [x] Update `docs/plugin-vision.md` §6.1's VCA-seam exception: the router now exists and the anchor envelope's multiply is still hardwired, which is a deliberate decision rather than an unmet intention.
- [x] Add `docs/lessons.md` entries via `python scripts/manage_lessons.py` for anything the six plans discovered.
- [x] Run `python scripts/check_doc_links.py` and `python scripts/check_comments.py`.
- [x] Ran `python scripts/run_screenshot_tests.py` once, at the end of the set: all three keys pass at 0.00% differing, so there was nothing to approve.
- [x] Commit.
