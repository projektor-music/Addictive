# Overtone lower bar — 1 of 4: the chain frame, the flow path, and the locked slot

## Status

**ACTIVE.** Written 2026-09-05 from a grilling session (17 decisions, recorded in
`docs/plugin-vision.md` §22.8 and summarised in "Decisions this plan inherits" below). Nothing
implemented yet.

- **Next:** Chapter 1 — the APVTS parameters and the engine's cook/tail split, tests first.
- **Drift/blockers:** none. Every file, line number and constant cited below was read against the
  working tree on 2026-09-05, with `docs/plans/` holding only the finished musical-scale plan.

**This is the first of a four-plan set from one grilling session**, which is CLAUDE.md's stated
exception to the 1–2-plan cap. The order is fixed:

1. **this plan** — chain frame, flow path, locked slot
2. `2026-09-05_overtone-lower-bar-2-insert-infrastructure.md`
3. `2026-09-05_overtone-lower-bar-3-floating-windows.md`
4. `2026-09-05_overtone-lower-bar-4-remap-insert.md`

---

## Why this plan is first

It is the only one of the four that puts something on screen and something in the ears without
depending on anything else being built. The developer said twice during the grilling session that
they will judge this interface visually once it exists — *"build into the current interface, don't
touch the vertical spacing at all, once I see an interface I'll judge"* — so the sequencing puts a
judgeable artefact first and the large subsystems (insert infrastructure, floating windows) after.

It also builds the engine pipeline every later plan depends on. The locked slot's phase and
randomization controls are the first customers of the **shared cook + per-voice tail** split, and
the insert chain in plan 2 is the second. Getting that pipeline right with three simple controls is
much cheaper than getting it right underneath an effect chain.

---

## Decisions this plan inherits

From the 2026-09-05 grilling session. The full reasoning, including rejected alternatives, is in
`docs/plugin-vision.md` §22.8.

- **The bar draws six slots**: five insert slots plus the locked slot, laid **right → left**, with
  the flow turning **up** into the tuning and harmonic components at the left end. The locked slot
  is **leftmost and last** in signal order.
- **The chain runs as a shared "cook" plus a per-voice tail.** A dirty check on the audio thread
  recomputes cooked arrays when inputs change — the same pattern `tuningValuesChanged()` already
  uses — and per-voice work happens at note-on.
- **Geometry is fixed and not to be touched.** `generatorHeightReduction` stays 150, the lane stays
  221 px, `OvertoneConfig`'s 3:5 split stays. The bar is ~76 px tall.
- **The locked slot carries three controls**: Phase, Randomization, Harmonic count. The
  "progressive per-note phase offset" §22.8 lists is **deferred** — see `docs/deferred.md`.
- **Randomization rolls once per note**, applied equally to every harmonic, **symmetric around the
  phase value**.
- **Flow is one continuous stroked path**, right → left, bending up at the left end.

---

## Files to be touched

**Created**

| File | What it is |
|---|---|
| `src/Generate/Overtone/Units/HarmonicChainComponent.h/.cpp` | The lower bar: positions six slots, paints the flow path |
| `src/Generate/Overtone/Units/HarmonicChainConfig.h` | Left gutter, gutter width, path stroke, path colour keys |
| `src/Generate/Overtone/Units/HarmonicBasicsComponent.h/.cpp` | The locked slot: Phase, Randomization, Harmonic count |
| `src/Generate/Overtone/Units/HarmonicBasicsConfig.h` | Its panel key, column widths, label widths |
| `src/Tests/UnitTests/OvertoneCookTests.cpp` | The cook/tail split, randomization distribution, count truncation |
| `src/Tests/UnitTests/HarmonicChainLayoutTests.cpp` | Slot positions, gutter arithmetic, path endpoints |
| `src/Tests/UnitTests/HarmonicBasicsTests.cpp` | The three controls' wiring and ranges |
| `docs/human-documentation/src/Generate/Overtone/Units/HarmonicChainComponent.md` | Mirrored design doc |
| `docs/human-documentation/src/Generate/Overtone/Units/HarmonicBasicsComponent.md` | Mirrored design doc |

**Modified**

| File | Change |
|---|---|
| `src/Core/Parameters/ParameterConfigs.h` | Three new APVTS params under the frozen naming scheme |
| `src/Generate/Overtone/OvertoneEngine.h/.cpp` | Cooked arrays, dirty check, per-voice tail, count truncation |
| `src/Generate/Overtone/OvertoneComponent.h/.cpp` | Owns the chain; `resized()` gives it the lower region |
| `src/Graphics/Configs/ConfigKeys.h` | `HarmonicChainType`, `HarmonicBasicsType`, panel + colour keys |
| `src/Graphics/Configs/ConfigFactory.h/.cpp` | Registrations, getters, setters for both configs |
| `docs/structure.md` | The four new source files |
| `docs/glossary.md` | "cooked arrays", "per-voice tail", "locked slot", "insert slot" |
| `docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md` | Now owns a second row |
| `docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md` | The cook/tail split |
| `tests/screenshots/` | New baselines for both components |
| `tests/audio/baselines/` | A null case with phase engaged |

---

## Chapter 1 — the parameters and the engine pipeline

This chapter is where the audible behaviour lands, and it comes first because the interface in
Chapter 2 has nothing to bind to until it exists. It is also the chapter that establishes the
cook/tail split that plans 2 and 4 build on, so its shape matters more than its size.

The split exists because the locked slot's controls do not all apply at the same point. Phase and
harmonic count are identical for every sounding voice, so computing them once and sharing the result
is both cheaper and more correct. Randomization is different **per note** by definition, so it
cannot be shared and has to be applied when a voice starts.

**Design pattern.** A dirty-check-then-recompute cache, mirroring `tuningValuesChanged()` /
`retuneAllActiveNotes()` (`OvertoneEngine.cpp:365-381`) exactly. That function is the proven
precedent: it reads a small tuple of parameter values each block, compares against a remembered
copy, and only does expensive work when they differ. The cook is the second customer of that
pattern, not a new one.

**What the rest of the codebase can rely on when this chapter is done.** `OvertoneEngine` exposes
no new public surface at all. The cooked arrays are private, and `noteOn()` reads them instead of
reading domain state directly. That is deliberate — nothing outside the engine should be able to
observe an intermediate stage of the chain, because plans 2 and 4 will insert stages into it.

**Conventions that apply.** `docs/conventions.md`'s parameter-tier rule (which values are APVTS and
which are domain state), and its real-time-safety rules for anything reachable from `processBlock()`.

### Parameters

Three APVTS parameters, under the naming scheme frozen in the grilling session. The oscillator index
is carried now even though only oscillator 1 exists, because renaming a parameter later breaks every
saved automation lane:

| ID | Range | Default | Notes |
|---|---|---|---|
| `osc1_basics_phase` | 0 .. 360 ° | 0 | Added to every harmonic's phase in the cook |
| `osc1_basics_randomize` | 0 .. 100 % | 0 | Half-width of the per-note roll, as a fraction of a cycle |
| `osc1_basics_count` | 1 .. 512 | 512 | Harmonic count, truncating at the END of the chain |

All three are APVTS rather than domain state under the tier rule: each is a continuous or stepped
scalar a producer would plausibly automate. Sweeping harmonic count is a classic additive gesture,
which is the specific argument for `count` not being domain state despite being an integer.

### The cook

Three private arrays on the engine — `cookedVolumes`, `cookedPhases`, `cookedRatios` — each
`Constants::harmonicAmount` long. Recomputed when the dirty check fires:

```cpp
bool OvertoneEngine::chainInputsChanged()
{
    // Same shape as tuningValuesChanged(): a small tuple compared against a remembered copy.
    // The three array versions come from DomainStateRegistry::getVersion(), which is documented
    // as compare-for-inequality-only -- it wraps, and a wrap is indistinguishable from a change.
    const ChainInputs current {
        basicsParams.phase->load(),
        basicsParams.count->load(),
        domainState.getVersion(harmonicVolumeHandle),
        domainState.getVersion(harmonicPhaseHandle),
        domainState.getVersion(harmonicRatioHandle)
    };

    if (current == lastSeenChainInputs)
        return false;

    lastSeenChainInputs = current;
    return true;
}
```

Note what is **absent** from that tuple: `randomize`. Randomization does not participate in the cook
at all, so changing it must not invalidate the cook or force a retune of sounding voices — a note
has already rolled its value, and changing the amount afterwards should not move a sounding note.

The cook itself, for this plan, is short:

```cpp
void OvertoneEngine::recookArrays()
{
    const float phaseOffset = basicsParams.phase->load() / 360.0f;   // degrees -> cycle fraction
    const int   count       = roundToInt(basicsParams.count->load());

    for (int h = 0; h < Constants::harmonicAmount; ++h)
    {
        cookedVolumes[h] = (h < count) ? domainState.get(harmonicVolumeHandle, h) : 0.0f;
        cookedPhases[h]  = std::fmod(domainState.get(harmonicPhaseHandle, h) + phaseOffset, 1.0f);
        cookedRatios[h]  = domainState.get(harmonicRatioHandle, h);
    }
}
```

`count` truncates by **zeroing volume** rather than by shortening a loop, because a zero-volume
harmonic already costs nothing meaningful downstream and `retuneHarmonics()` already has a
zeroed-state path for silenced harmonics. Shortening a loop bound would have to agree with
`computeActiveHarmonicCount()`, which is a second place to get it wrong.

**Units.** Phase is a **0..1 cycle fraction** everywhere inside the engine, matching
`ActiveNote::phases` and `WaveformReconstruction`'s stated convention. The degrees-to-fraction
conversion happens once, at the parameter boundary above, and nowhere else.

### The per-voice tail

`noteOn()` currently reads domain state directly (`OvertoneEngine.cpp:527-534`). It changes to read
the cooked arrays and then apply the roll:

```cpp
    const float roll = randomPhaseRoll();   // symmetric; exactly 0 when randomize == 0

    for (int h = 0; h < Constants::harmonicAmount; ++h)
    {
        note.volumes[h] = cookedVolumes[h];
        note.phases[h]  = std::fmod(cookedPhases[h] + roll + 1.0f, 1.0f);
        note.ratios[h]  = cookedRatios[h];
    }
```

`randomPhaseRoll()` returns a value in ±`(randomize/100) * 0.5` cycles — **symmetric around the
phase value**, so raising randomization widens the spread without dragging the average start point
anywhere. At 100 % that is ±0.5 cycles, i.e. the full cycle; at 0 % it is exactly 0, so the note
starts exactly at the phase setting. The `+ 1.0f` before the `fmod` is what stops a negative roll
producing a negative phase.

One roll per **note**, added equally to every harmonic — so the waveform rotates as a whole and the
phase relationships drawn in the harmonic editor are preserved. Per-harmonic scrambling is
deliberately not this control's job; §22.8 lists a "random" harmonic effect as a candidate insert,
which is its home.

**Determinism.** The RNG is a `juce::Random` member seeded at `prepareToPlay()`, with **no
user-facing seed control**. §11's R7 already settled that shape ("a seed can be injected at the
internal RNG boundary only if test reproducibility ever needs it"), and §21's null-testing
requirement is that need arriving. The null-test runner must reset it at render start.

### Checkboxes

- [ ] **Tests first.** Add `src/Tests/UnitTests/OvertoneCookTests.cpp` and watch each case fail
      before implementing:
  - [ ] Phase 180° with randomization 0 puts every harmonic's `note.phases[h]` exactly half a cycle
        ahead of its drawn value, on a note-on with default arrays.
  - [ ] Randomization 0 makes two successive note-ons produce **identical** phase arrays.
  - [ ] Randomization 100 % over many note-ons produces rolls spanning close to a full cycle with a
        mean near the phase setting — the symmetry claim, tested as a distribution rather than one draw.
  - [ ] Randomization > 0 adds the **same** roll to every harmonic within one note (assert on the
        differences between harmonics, not on the values).
  - [ ] Count 64 leaves harmonics 64..511 at zero volume and harmonics 0..63 untouched.
  - [ ] Changing `randomize` does **not** re-cook (a sounding note's phases are unchanged after it moves).
  - [ ] Changing `phase` **does** re-cook and retune sounding notes.
- [ ] Declare the three APVTS parameters in `ParameterConfigs.h` under the frozen naming scheme.
- [ ] Add the cooked arrays, `ChainInputs`, `chainInputsChanged()` and `recookArrays()` to
      `OvertoneEngine`, called from `processBlock()` beside the existing tuning dirty check.
- [ ] Rewrite `noteOn()`'s array copy to read cooked arrays and apply the roll.
- [ ] Seed the RNG in `prepareToPlay()`; expose a reset hook for the null runner.
- [ ] `run_unit_tests.py` — all cases green.
- [ ] Add a null case with phase 90° and randomization 0 (deterministic), approve its baseline, and
      confirm every **existing** null case is still bit-identical at RMS 0.000000 — with the three
      parameters at their defaults the cook must be a pure copy.
- [ ] Commit.

---

## Chapter 2 — the locked slot component

`HarmonicBasicsComponent` is the leftmost slot. It is a `PanelComponent` with a header carrying its
name and **no close button and no pop-out button** — it is locked, so there is nothing to remove,
and nothing on it needs more room than the face gives.

**Design pattern.** Same shape as `OutputSectionComponent`: a `PanelComponent` subclass that resolves
one config key, builds a small fixed set of controls and binds them to the registry. Read that class
before writing this one.

**Layout.** ~175 × 76 outer, 20 px header, leaving ~169 × 50 of content for three columns of ~56 px.
Each column is a label over a draggable value using `TextLabelDraggableComponent` — the control shape
follows §4.1's input-control principle: these are scalars with no spatial mental model, so a
draggable numeric label is right and a rotary is not.

```
+-----------------------------------+
| Basics                            |  20px header, no buttons
+-----------------------------------+
|  PHASE     RANDOM     COUNT       |  labels
|   180        45%       512        |  draggable values
+-----------------------------------+
   ~56px      ~56px      ~56px
```

**Three controls, not four.** The developer cut "progressive per-note phase offset" during the
grilling session specifically because they wanted to see whether the module gets cluttered before
adding to it. Three columns at 56 px is materially less cramped than four at 42 px, which is itself
evidence for that instinct. **Do not add a fourth control to this face without asking.**

**Contract once done.** The component owns no state: all three values live in APVTS and the component
is a view over them. It must survive a parameter moving underneath it (a preset load, a host
automation lane) by reflecting the new value, which means binding both directions.

### Checkboxes

- [ ] **Tests first.** `src/Tests/UnitTests/HarmonicBasicsTests.cpp`:
  - [ ] Each control reads its parameter's current value on construction.
  - [ ] Dragging a control writes the parameter; writing the parameter updates the control.
  - [ ] Values clamp at their range ends and display with the right units (`°`, `%`, bare integer).
- [ ] Add `HarmonicBasicsType` to `ConfigKeys.h`, plus its panel key and any colour keys.
- [ ] Add `HarmonicBasicsConfig.h`; register it in `ConfigFactory` (getter + setter, following
      `OutputSectionConfig`'s registration verbatim).
- [ ] Build `HarmonicBasicsComponent`.
- [ ] Add a screenshot baseline and **look at it** before approving.
- [ ] `check_comments.py` and `check_doc_links.py` both at 0.
- [ ] Commit.

---

## Chapter 3 — the chain frame and the flow path

`HarmonicChainComponent` is the bar itself. In this plan it holds the locked slot and **five grey "+"
dummies**; plan 2 makes the dummies real. Building the frame now rather than folding it into plan 2
is deliberate: the flow path's arithmetic is the part most likely to need visual iteration, and the
developer wants to judge it early.

**Layout arithmetic.** Generator content is ~1190 px wide. The bar reserves a left gutter for the
up-turn, then six slots separated by five gutters:

```
  leftGutter + 6*slotWidth + 5*gutterWidth  ==  available width
       24    +   6 * 175   +    5 * 22      ==  1184
```

Slot width is **derived, not authored**: the config authors `leftGutter` and `gutterWidth`, and the
component divides the remainder six ways. A window resize then widens the slots rather than leaving a
ragged right edge, and the arithmetic has exactly one owner.

**The flow path.** One stroked `juce::Path`, rebuilt in `resized()` and painted in `paint()`:

- Enters at the **right** edge of the rightmost slot, runs left through every gutter at the bar's
  vertical centre.
- At the left gutter it turns **up** and terminates at the bar's top edge, under the tuning panel and
  harmonic editor — §22.8's "then up into the two pitch components".
- Arrowheads at intervals along the run, pointing left, plus one at the top of the up-turn.
- The segment passing an **empty** slot is drawn dimmed, so "signal passes through untouched" reads.

A single path was chosen over discrete arrow glyphs because the up-turn is then part of the same
gesture rather than a special-cased second glyph type. A three-strand variant (one strand per target,
lit where an insert touches it) was offered and declined — its stated cost was visual noise in a
22 px gutter. If the single path reads as too plain once on screen, that variant is the documented
next thing to try, and it needs no structural change to reach.

**Contract once done.** `HarmonicChainComponent` exposes slot bounds and nothing else. It does not
know what an insert *is* — plan 2 gives it children to hold. Keeping that boundary is what lets plan
2 be a plan about inserts rather than a plan about the bar.

### Checkboxes

- [ ] **Tests first.** `src/Tests/UnitTests/HarmonicChainLayoutTests.cpp`:
  - [ ] Six slots positioned left-to-right with the locked slot at index 0.
  - [ ] `leftGutter + 6*slotWidth + 5*gutterWidth` equals the content width, at three different
        component widths including the minimum.
  - [ ] The path's leftmost point is inside the left gutter and its topmost point is at the content
        top — the up-turn actually turns up.
  - [ ] Slot widths stay equal to each other under a resize (no accumulated rounding drift).
- [ ] Add `HarmonicChainType` to `ConfigKeys.h` plus panel and path colour keys.
- [ ] Add `HarmonicChainConfig.h`; register in `ConfigFactory`.
- [ ] Build `HarmonicChainComponent` with the locked slot plus five placeholder dummies.
- [ ] Add screenshot baselines (empty chain; chain with the locked slot populated).
- [ ] Commit.

---

## Chapter 4 — wiring it into the generator

`OvertoneComponent::resized()` currently removes the top 3/5 and lays out one row
(`OvertoneComponent.cpp:52-70`), leaving the remainder unused. This chapter gives the remainder to
the chain. The change is small and deliberately so: the class's documented job is *"it positions
blocks and lays out no controls of its own"*, and that stays true.

```cpp
    auto top = bounds.removeFromTop((bounds.getHeight() / config.getTopRowDenominator())
                                        * config.getTopRowNumerator());

    layoutRow({ tuningPanel.get(), harmonicEditor.get(), waveformDisplay.get(),
                outputSection.get() }, top);

    harmonicChain->setBounds(bounds);   // whatever the top row did not take

    PanelComponent::resized();
```

The `PanelComponent::resized()` call must stay **last** — the existing comment explains why
(`updateChildVisibility()` hides children still sitting at y=0), and adding a fifth child makes that
ordering matter more, not less.

### Checkboxes

- [ ] Add the `harmonicChain` member, construct it, `addAndMakeVisible`.
- [ ] Give it the remaining bounds in `resized()`, before the base call.
- [ ] Extend the generator screenshot baseline; **look at it** before approving — this is the frame
      the developer said they would judge visually.
- [ ] Update `docs/structure.md` with the four new source files.
- [ ] Write the two new mirrored docs under
      `docs/human-documentation/src/Generate/Overtone/Units/`, and update `OvertoneComponent.md` and
      `OvertoneEngine.md` for the second row and the cook/tail split.
- [ ] Add the four glossary terms: **cooked arrays**, **per-voice tail**, **locked slot**,
      **insert slot**.
- [ ] `check_doc_links.py` at 0.
- [ ] Commit.

---

## Known issues

*(Append anything found during implementation that is out of scope for this plan.)*

- The three-strand flow variant was offered and declined on visual-noise grounds before anything was
  on screen. If the single path reads as too plain, it is the documented next thing to try.
- Component names (`HarmonicChainComponent`, `HarmonicBasicsComponent`) are proposals from the
  planning session, not developer-chosen. They propagate into four plans, the docs mirror and
  `ConfigKeys`, so raise a rename before Chapter 2 rather than after.
