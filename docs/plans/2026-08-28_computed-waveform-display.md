# The computed waveform display

✅ **Blocker clear as of 2026-08-28.** This file carried a ⛔ banner against
`docs/plans/2026-08-27_harmonic-arrays-to-domain-state.md`, which has since finished all six chapters.
The dependency was never technical — it was the 1–2 plan cap and the "most recently touched is active"
rule, which would otherwise have picked the wrong file after a context reset. **This is now the active
plan**, and the only unfinished one in `docs/plans/`.

**Status: FINISHED 2026-08-29. All four chapters complete.**

The generator row has no placeholders left. The computed waveform view is built, tested and documented;
the two measured views remain blocked on P2, which this plan never touched and never needed.

- **What shipped:** a headless inverse-FFT reconstruction with a direct-summation test; the block itself,
  replacing the row's last grey panel; two vertical scale modes behind a caret button and a menu; and the
  documentation pass across the design record, the vision, `conventions.md` and the glossary.
- **Awaiting the developer's own review**, then manual archiving. Known issues below are the first input
  to whatever plan comes next.

**Decisions taken during implementation that the plan left open:**

- **The `WaveformDisplayPanel_*` colour keys were REUSED, not retired.** The panel key already declared
  both-axes-flex, which is exactly what the real block wants, so keeping it is what kept the row's shape —
  and `layoutRow()`'s fixed/flexible mix — identical across the swap. Their colours took the same
  transition the output module's took the day before: `Transparent` fill and `Color_1` outline become
  `Background_1` and `Foreground_2`.
- **The config carries no background, outline, padding or fixed size.** All four are reached through the
  panel child key, because `PanelComponent` already resolves and paints them. Restating them would be a
  second place the same appearance could be decided from, and the loser would lose silently.
  `WaveformDisplay_Padding` (6px) is registered on the `PanelConfig`, where the base class actually reads
  it from — see Known issues for the sibling that got this wrong.
- **The 2048-point path is rebuilt per paint and was NOT decimated.** Nothing measured it as slow.
- **The scale mode is SESSION-LOCAL, not persisted.** Asked and answered by the developer on 2026-08-29
  rather than defaulted to. `UserSettingsManager` would make it stick; nothing said it should, and a
  persisted mode is also state a headless render would have to pose. Preset state was rejected outright:
  it would give this block a write path to the registry and cost it the read-only property its header
  states.
- **The key count was larger than the plan estimated.** "One `ButtonIconType`, one `MenuDropdownType`"
  became fourteen keys once the colour roles are counted: a `MenuItemType` too, nine `StateColorType`s and
  two `EdgeType`s. None are shared with the preset browser's or the envelope graph's equivalents despite
  resolving to the same palette roles — rule 7 shares a colour key only between owners co-located by
  design.

**Three findings from implementing this plan that outlive it:**

- **Decision 4's arithmetic was wrong by half.** It rejected a fixed ±1 axis because "512 partials at
  0.67/n peak around 2.47". Measured, the default sawtooth peaks at **1.2387** — the alternating phase
  defaults exist specifically to keep its crest factor low, and the estimate did not carry that through.
  **The conclusion still holds** (1.24 still overflows a ±1 axis), but the consequence is one the plan did
  not anticipate: a handful of near-aligned partials easily exceeds the reference, so overflow in absolute
  mode is a normal sight rather than an edge case. Computing the reference rather than authoring it is what
  made this a discovery instead of a shipped bug.
- **The absolute-on-default baseline the plan specified cannot test what it was added for.** It comes back
  pixel-identical to the normalised one, which is the mode's claim holding *exactly* — but identical also
  means a bug making absolute fall back to normalised would pass it. A second entry was added, the same
  sparse patch in both modes, where the two visibly disagree. Both are kept: one pins the reference, the
  other pins the branch.
- **A real-only inverse FFT silently drops the phase of any partial on the bin at half the transform size.**
  At 1024 points harmonic 512 lands exactly there. Order 11 and a `static_assert` are the fix; nothing else
  would ever have surfaced it, since the failure mode is one wrong partial in an otherwise plausible
  waveform.

**Where this came from.** `docs/plans/2026-08-25_overtone-generator-design.md`, decisions **W1**, **W2**,
**W4** and **W5**, plus a short question round on 2026-08-28 that settled the three things those left
open. That file holds the *why* for the display existing at all; this file holds the *what*, and the
five decisions below hold the *why* for everything it did not already settle.

**This is plan 4 of the OvertoneGenerator set**, and the last of the two placeholder blocks. The design
record's own plan order names it as such. Plans 1–3 are finished.

---

## The five decisions this plan rests on

The first two are lifted from the design record. The last three were settled on 2026-08-28 and are
recorded here because they exist nowhere else.

1. **The computed view is a pure function of the arrays, and needs neither P1 nor P2.** It is the only
   one of the display's three views that is buildable today: the measured waveform (W5) and the
   measured spectrum (W3) both need the lock-free audio→UI path that does not exist and has not been
   grilled. §22.8 calls this view a "settings-derived preview before first playback / while editing
   with modulations zeroed" — deterministic, correct before a note has ever been played, and the only
   view that can carry a screenshot baseline.
2. **There is no computed spectrum, and there never will be** (W4). The Hz axis needs a fundamental;
   the arrays only say "harmonic *h* sits at ratio × f0", so with no note sounding there is no
   horizontal position to draw a partial at. **This plan must not invent a reference pitch** — every
   candidate fix for that invented one, which is why the cell was dropped rather than designed. The
   computed view is on a **phase axis**, not a time axis, which is also why Nyquist does not enter into
   it: there is no sample rate here.
3. **The cycle is reconstructed by inverse FFT, not by summing sines per pixel.** The design record's
   own "useful irony" note is the argument: a time-domain waveform drawn from 512 partials *is* an
   inverse Fourier transform, and the technique rejected for the **engine** (windowing across
   `processBlock()` boundaries) is perfectly fine for a **display**, where there are no block
   boundaries to carry a window across. One transform per refresh rather than ~150,000 sine calls.
   *Accepted cost, stated plainly:* **an FFT bin is an integer position, so the ratio array cannot be
   honoured.** Nothing can write a non-integer ratio yet, so the loss is currently theoretical — but
   the remap insert is exactly the thing that ends that, and it will have to face this. See Known
   issues.
4. **Two vertical scale modes: normalised by default, absolute available.** Normalised divides by the
   current cycle's own peak, so shape is readable at any level. Absolute is anchored so that **the
   default sawtooth fills the view exactly**, which makes level comparable between patches — halving
   harmonic 1 makes the trace visibly smaller, because it is. *Rejected:* a single fixed ±1 axis,
   because 512 partials at 0.67/n peak around 2.47 and the plugin would open showing a squared-off
   trace; and normalise-only, because it cannot show that one patch is louder than another.
5. **The scale mode lives behind an arrow icon opening a menu, built now.** One binary option does not
   need a menu today; the affordance is built anyway so the block's chrome is settled once and absorbs
   the view selector when the measured views arrive. **This is deliberately the bet W2 declined to make
   about the selector itself** — the difference is that a menu *host* is view-agnostic where a
   three-entry selector would have had to name two views that do not exist. *Rejected:* click-the-trace
   to toggle (no new chrome, but a hidden gesture and no room to grow) and a NORM/ABS button pair
   (visible and matches the output module's toggles, but does not scale past three or four options and
   spends horizontal space the view selector will want).

---

## Files to be touched

**Created:**

| File | What |
|---|---|
| `src/Generate/Overtone/WaveformReconstruction.h` / `.cpp` | The pure array→cycle function. No UI, no registry, no JUCE component. |
| `src/Generate/Overtone/Units/WaveformDisplayComponent.h` / `.cpp` | The block itself: draws the trace, hosts the options menu. |
| `src/Generate/Overtone/Units/WaveformDisplayConfig.h` | Its style/behaviour config, beside the component as `HarmonicEditorConfig` and `OutputSectionConfig` are. |
| `src/Tests/UnitTests/WaveformReconstructionTests.cpp` | The reconstruction against a direct-summation reference. |
| `docs/human-documentation/src/Generate/Overtone/WaveformReconstruction.md` | Mirrored design-reasoning doc. |
| `docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md` | Mirrored design-reasoning doc. |
| `docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayConfig.md` | Mirrored design-reasoning doc. |

**Modified:**

| File | What |
|---|---|
| `src/Generate/Overtone/OvertoneComponent.h` / `.cpp` | The placeholder `PanelComponent` becomes the real component; it needs `domainState` and `watcher`, both of which that class already holds. |
| `src/Graphics/Configs/ConfigKeys.h` | A `WaveformDisplayType` enum, one `ButtonIconType`, one `MenuDropdownType`, and the state-colour keys the trace needs. |
| `src/Graphics/Configs/ConfigFactory.h` / `.cpp` | Registration and accessors for `WaveformDisplayConfig`, following the 14 existing get/set pairs. |
| `src/Tests/ScreenshotTestRunner.h` / `.cpp` | Entries for the block in both scale modes, and one posed non-default patch. |
| `src/Tests/UnitTests/ConfigFactoryTests.cpp` | The new config's round-trip case, following the existing pattern. |
| `docs/structure.md`, `docs/conventions.md`, `docs/glossary.md`, `docs/lessons.md` | As the work makes them stale. |
| `docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md`, `.../_module.md` | The row's third child stops being a placeholder. |
| `docs/plans/2026-08-25_overtone-generator-design.md` | Tick W1, W2, W4; record that W5's computed half is done and its measured half is not. |

**Not touched, deliberately:** `OvertoneEngine` (this reads the same arrays, it does not go near the
audio path), `DomainStateRegistry`, `DomainStateWatcher`, `PresetSerializer`, and the harmonic ratio
array — see decision 3.

---

## Chapter 1 — The reconstruction, headless

The whole numerical half, with no component anywhere near it. This is the
[`EnvelopeCurve`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphComponent.md) pattern applied
again: `AhdsrGraphComponent` draws its curve by sampling `EnvelopeCurve::apply()` and nothing else,
precisely so the drawn line and the heard envelope cannot disagree. The same rule holds here — one
function turns arrays into a cycle, and the component's only job is to put it on screen.

Doing it first is also what makes the FFT's conventions safe to rely on. **JUCE's sign and scaling
conventions for `performRealOnlyInverseTransform()` are not going to be asserted from memory in this
plan** — Chapter 1's test pins them against a direct-summation reference, and that test is the reason
the display cannot quietly draw a phase-inverted or half-amplitude cycle.

**Design pattern:** a free-function namespace over plain arrays, no state, no dependencies beyond
`juce::dsp::FFT`. **Underlying systems:** none — it takes floats and returns floats. **Conventions:**
`docs/conventions.md`'s comment rules; the contract belongs in the header.

### The interface

```cpp
// src/Generate/Overtone/WaveformReconstruction.h

namespace WaveformReconstruction
{
    /**
        How many samples one reconstructed cycle holds. Also the FFT's transform size.

        Order 11 (2048 points), not order 10. With 512 harmonics a 1024-point transform puts the top
        partial exactly on the Nyquist bin, which on a real-only transform can carry no imaginary
        part -- so harmonic 512 would silently lose its phase. At 2048 every bin from 1 to 512 sits
        well below the Nyquist bin at 1024.
    */
    inline constexpr int fftOrder = 11;
    inline constexpr int cycleSamples = 1 << fftOrder;

    using Cycle = std::array<float, cycleSamples>;
    using HarmonicArray = std::array<float, Constants::harmonicAmount>;

    /**
        One cycle of the waveform the given volume and phase arrays describe.

        @param volumes     Per-harmonic amplitude, 0..1. Element e is the (e+1)th partial.
        @param phases      Per-harmonic phase as a 0..1 fraction of a cycle -- not radians.
        @param activeCount How many leading elements to use; the rest are treated as silent.
        @param out         Filled with one complete cycle on a phase axis.
    */
    void reconstruct(const HarmonicArray& volumes, const HarmonicArray& phases,
                     int activeCount, Cycle& out);

    /** The largest absolute sample in `cycle`, or 0 for a silent one. */
    [[nodiscard]] float peakOf(const Cycle& cycle);
}
```

`activeCount` is read rather than assumed to be 512, so this is already correct when D11's harmonic-count
control lands and starts bounding the arrays — `DomainStateRegistry::getActiveCount()` is what the
caller passes, and it has no other caller yet.

### Steps

- [x] Create `WaveformReconstruction.h`/`.cpp` via
      `python scripts/new_file.py --name WaveformReconstruction --type cpp --dest src/Generate/Overtone`.
- [x] Implement `reconstruct()`: zero a `std::array<float, 2 * cycleSamples>`, write each active
      harmonic's amplitude and phase into bin `element + 1` as an interleaved complex pair, then one
      `juce::dsp::FFT(fftOrder).performRealOnlyInverseTransform()`, then copy the first `cycleSamples`
      floats out. **The FFT object is a member of nothing and is constructed per call for now** — it
      allocates its twiddle tables, which is why Chapter 2 hoists it; keep this function allocation-free
      of its own and let the caller own the transform later if profiling says so.
- [x] Write `src/Tests/UnitTests/WaveformReconstructionTests.cpp`. **The load-bearing case is a
      direct-summation reference** implemented in the test file: for a handful of synthetic arrays
      (one partial; two partials in quadrature; the real saw defaults), assert the reconstruction
      matches `Σ volumes[e] · sin(2π((e+1)·n/N + phases[e]))` within a tolerance that would catch a
      sign flip, a factor of two, or an off-by-one in the bin mapping — not one so loose that any of
      those pass.
- [x] Add cases for the edges: `activeCount == 0` gives silence; a single partial at phase 0 starts at
      zero and rises; the same partial at phase 0.25 starts at its peak; `peakOf()` on silence is 0.
- [x] Assert the top partial keeps its phase — the case order 10 would have broken. Reconstruct with
      only element 511 active at phase 0.25 and check the result is not identically what phase 0 gives.
- [x] Run `python scripts/run_unit_tests.py`.
- [x] Write `docs/human-documentation/src/Generate/Overtone/WaveformReconstruction.md`, including the
      order-11 reasoning and the ratio-array limitation from decision 3.
- [x] Run `python scripts/check_comments.py --details` and `python scripts/check_doc_links.py`.
- [x] Commit, scoped to this chapter.

---

## Chapter 2 — The block, drawing in normalised mode

The placeholder becomes a real component. It reads the two arrays out of domain state, reconstructs,
and draws — with one watch per array so an edit in the harmonic editor moves the trace. Normalised
mode only; the second mode and its menu are Chapter 3, so that this chapter's screenshot baseline is
about the *trace* and nothing else.

**Design pattern:** the same one `OutputSectionComponent` established two blocks to the right — a
`BaseComponent` subclass with a config beside it, reading domain state and polling through
`DomainStateWatcher`. **Underlying systems:** `DomainStateRegistry`, `DomainStateWatcher`,
`WaveformReconstruction`. **Conventions:** `docs/conventions.md` → "Domain state — one write path, and
a UI that polls"; the config/key/factory triple; `ColorManager` state-colour roles.

**Contract once done:** the generator row's third block draws the current patch's cycle, updates when
either array changes, and carries a screenshot baseline. It writes nothing — this is the plugin's first
purely-read-only block, and that is worth stating in its header, because every other component bound to
state so far also edits it.

### The refresh path

Two watches, not one, at divisor 4 — the rate the output module's toggles and the harmonic bank both
use:

```cpp
watcher.watch(this, volumeHandle, 4, [this] { refreshCycleFromState(); });
watcher.watch(this, phaseHandle, 4, [this] { refreshCycleFromState(); });
```

Two rather than one because they are two entries with two version counters, and either moving means the
picture is wrong. `refreshCycleFromState()` reads both arrays, reconstructs into a member `Cycle`, and
calls `repaint()` — **reconstruction happens on the watch tick, never in `paint()`.** A resize must not
pay for a transform, and `paint()` can be called for reasons that have nothing to do with the data.

**Seed at construction, before registering**, for the reason the harmonic bank has to: a watch never
fires on registration, so an editor reopened over an edited patch would otherwise come up showing the
saw it opened on.

### Steps

- [x] Add `ConfigKeys::WaveformDisplayType` with one entry, plus the state-colour keys the trace and
      its background need. The existing `WaveformDisplayPanel_*` colour keys are the placeholder
      panel's and can be reused or retired — decide when the config is written, and say which in the
      commit.
- [x] Create `WaveformDisplayConfig.h` beside the component, following `OutputSectionConfig.h`. It
      carries the trace colour role, the trace thickness, the background and outline roles, and the
      margin/padding keys. **No fixed width or height** — the block splits the row's remainder with the
      harmonic editor, and `layoutRow()` has no per-child weighting.
- [x] Register it in `ConfigFactory` (get/set pair, map member, `ConfigKeys` include) and add its
      round-trip case to `ConfigFactoryTests.cpp`, following the 14 existing ones.
- [x] Create `WaveformDisplayComponent.h`/`.cpp`. Constructor takes
      `(key, DomainStateRegistry&, DomainStateWatcher&)` — the same pair `HarmonicEditor` takes, and
      `OvertoneComponent` already holds both. Resolve both handles once; `jassert` they are valid.
- [x] Implement `refreshCycleFromState()` and seed-then-watch as above. `~WaveformDisplayComponent()`
      calls `watcher.unwatchAll(this)`.
- [x] Implement `paint()`: background, outline, then the trace as a `juce::Path` through
      `cycleSamples` points mapped across the content box, vertically centred, divided by
      `peakOf(cycle)`. **Guard a zero peak** — an all-silent patch draws a flat centre line rather than
      dividing by zero.
      - Sub-point: the path is built per paint from the stored cycle, which is 2048 points into a box
        a few hundred pixels wide. If that proves visibly slow, decimate to one point per pixel column
        — but measure before optimising, and say so in the commit either way.
- [x] Replace the placeholder in `OvertoneComponent`: the member type changes from `PanelComponent` to
      `WaveformDisplayComponent`, and the `layoutRow()` call needs no change.
- [x] Add a screenshot entry for the block at its default state, and a second with a posed non-default
      patch — write a few harmonics through `DomainStateRegistry::set()` in the entry's lambda, the way
      `poseParameter()` does for the automatable tier. A flat saw and a deliberately lumpy patch are
      two different pictures, and only the second would catch a bin-mapping error.
- [x] Run `python scripts/run_unit_tests.py` and `python scripts/run_screenshot_tests.py --details`,
      approving the new baselines.
- [x] Write the two mirrored docs; update `OvertoneComponent.md` and the folder's `_module.md`, both of
      which describe the block as a grey placeholder.
- [x] Update `docs/structure.md`.
- [x] Run `python scripts/check_comments.py --details` and `python scripts/check_doc_links.py`.
- [x] Commit, scoped to this chapter.

---

## Chapter 3 — The two scale modes and the options menu

Normalised is what ships in Chapter 2; this chapter adds absolute beside it and the affordance that
picks between them. Separate because the menu is chrome and the scale is arithmetic, and a screenshot
diff should be able to say which one moved.

**The absolute reference is computed, not authored.** "The default saw fills the view exactly" is made
true by construction: reconstruct the *declared defaults* once at construction —
`DomainStateConfigs::harmonicVolumeDefault()` and `harmonicPhaseDefault()` over
`Constants::harmonicAmount` — and take the peak. Absolute mode divides by that. An authored magic number
would be a second copy of a fact the defaults already own, and would silently stop being true the day
the saw changes.

**Design pattern:** `MenuListComponent` opened from a `ButtonIconComponent`, which is what
`MenuDropdownComponent::open()` already does — `list->showFor(*trigger, areaInLocalSpace)` handles
parenting, positioning and dismissal, so none of that is rebuilt here. **Conventions:** the menu's
`MenuNode` tree carries stable `id`s, never positional indices.

### Steps

- [x] Add a `ScaleMode` enum (`Normalised`, `Absolute`) to the component, defaulting to `Normalised`.
- [x] Compute the absolute reference at construction, as above. Store it; it never changes.
- [x] Branch the divisor in `paint()`: the cycle's own peak, or the stored reference. **Do not clamp in
      absolute mode** — a patch louder than the reference draws outside the box, and that is the
      information the mode exists to give. Clip to the content bounds so it does not paint over
      neighbours.
- [x] Add a `ButtonIconComponent` in a corner of the block and a `MenuListComponent` it opens, with a
      `Scale` folder holding two leaves (`normalised`, `absolute`). Add the two `ConfigKeys` entries
      the pair needs.
- [x] Wire the leaf ids back to `ScaleMode` and repaint on change. The chosen mode gets the menu's
      selected-id treatment, so reopening shows a tick against the current one.
- [x] **Decide whether the mode is a per-user setting or a per-session one**, and say which in the
      commit. `UserSettingsManager` exists and would make it persist; nothing yet says it should. If in
      doubt leave it session-local and record the question.
- [x] Add a screenshot entry for absolute mode on the default patch — it should be the frame where the
      saw fills the box exactly, which is the mode's own claim made checkable.
- [x] Run the unit and screenshot suites.
- [x] Update the two mirrored docs with the reference-is-computed reasoning and the menu-now decision.
- [x] Run `python scripts/check_comments.py --details` and `python scripts/check_doc_links.py`.
- [x] Commit, scoped to this chapter.

---

## Chapter 4 — Documentation this block makes stale

- [x] `docs/plans/2026-08-25_overtone-generator-design.md` — tick **W1**, **W2** and **W4**. **W5 is
      half-done and must say so**: its computed one-cycle half ships here, its triggered oscilloscope
      half does not and cannot until P2 exists.
- [x] The same file's **P2** entry — it still gates two of three views, so it stays open; add that the
      computed view shipped without it, which is what P2's own "what is actually buildable today"
      section predicted.
- [x] The same file's **open branches** — the W2 toggles-vs-selector question is now partly answered
      (no selector yet, a menu host instead); the oscilloscope's triggering rule is untouched.
- [x] `docs/plugin-vision.md` §22.8 — the waveform display's line describes a settings-derived preview
      and "long-term a toggle to a real-time post-effects harmonic spectrum view". The first half is
      now built; the second is W3's fixed-Hz analyser rather than a harmonic view, which the design
      record already decided and the vision has not caught up with.
- [x] `docs/conventions.md` — record the read-only-block pattern if Chapter 2 establishes one worth
      naming: a component that watches domain state and never writes it.
- [x] `docs/lessons.md` via `python scripts/manage_lessons.py` — whatever Chapter 1's FFT convention
      work turns up. The bin-512-loses-its-phase trap is a strong candidate and is exactly the kind of
      thing that would otherwise be re-learned.
- [x] Run `python scripts/check_doc_links.py` and `python scripts/check_comments.py --details`.
- [x] Commit, scoped to this chapter.

---

## Known issues

*Appended to as work proceeds. First input to whatever plan comes next.*

- **The ratio array is not honoured, and the remap insert is what ends that.** An FFT bin is an integer
  position, so a partial at a non-integer ratio has nowhere to go in this reconstruction. Nothing can
  write a non-integer ratio today, so the display is currently exact — but the remap insert (D9) is
  precisely the thing that will produce them, and whatever plan builds it has to decide between a
  direct-summation path for the display, a much longer transform, or a stated limitation. **The choice
  was made knowingly**, with the alternative and its one advantage on the table.
- **Two of the display's three views are still missing**, and both are blocked on P2 — the lock-free
  audio→UI snapshot path, which does not exist and has not been grilled. The block's chrome is built to
  absorb them; nothing else about them is designed.
- **`ScreenshotTestRunner`'s entry order is load-bearing and nothing enforces it.** The two
  sparse-patch entries leave non-default harmonic state behind, and the `HarmonicEditor` entry
  earlier in the list does not pose its own defaults — it is only safe because it runs first. A new
  entry appended after the waveform ones that reads the harmonic arrays would silently photograph a
  five-partial patch. The runner has no per-entry isolation and no way to declare a dependency;
  worth considering whether `poseDomainStateDefaults()` should simply be unconditional.

- **The menu hosts one binary option.** That is over-built for today by construction and is decision 5's
  accepted cost. If the measured views end up wanting a different affordance entirely, this is the piece
  to revisit.

- **`OutputSectionConfig::getPaddingKey()` is dead, and the module's authored 8px inset has never
  been applied.** `PanelComponent::getPaddingKey()` forwards the *PanelConfig's* key, which is
  `std::nullopt` for `OutputSectionPanel`, so nothing ever reads `OutputSectionComponent_Padding`.
  Found 2026-08-28 while deciding where this block's own padding should live; this block registers
  its padding on the `PanelConfig` instead, so it does not repeat it. Fixing the output module is a
  one-line config change plus a re-approved screenshot baseline, and is deliberately not folded into
  this plan.

- **`Overtone/_module.md`'s Reference list was already incomplete before this plan touched it.** It
  indexes `OvertoneComponent`, `OvertoneEngine`, `TuningPanelComponent` and `HarmonicEditor`, but not
  `OvertoneConfig.md`, `OutputSectionComponent.md` or `OutputSectionConfig.md`, all of which exist.
  Chapter 1 added its own entry and left the pre-existing gaps alone rather than widening its scope;
  Chapter 2 is already opening that file and is the cheap place to close them.
