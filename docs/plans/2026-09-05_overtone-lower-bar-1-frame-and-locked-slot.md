# Overtone lower bar — 1 of 4: the chain frame, the flow path, and the locked slot

## Status

**FINISHED 2026-09-05.** All four chapters implemented, tested and committed. Written the same day
from a grilling session (17 decisions, recorded in `docs/plugin-vision.md` §22.8 and summarised in
"Decisions this plan inherits" below).

- **What shipped:** three APVTS parameters and the engine's shared-cook / per-voice-tail split;
  `HarmonicGlobalsComponent`, the locked slot; `EffectsStripComponent`, the six-slot bar with its
  flow path; and the generator's second row. Four unit suites, five screenshot baselines and one
  null case added. Every suite green, both checkers at 0, and all five pre-existing null baselines
  still bit-identical at RMS 0.000000.
- **Verified rather than assumed:** three separate neuterings, each watched to fail — the locked
  slot's content-top clamp, the strip's tiling arithmetic (ragged edge at width 141) and the flow's
  up-turn.
- **Next:** `2026-09-05_overtone-lower-bar-2-insert-infrastructure.md`. **Read this plan's Known
  issues first** — it is the first input to that plan, and it opens with a confirm-first question
  about shipping a parameter-free `Scatter` insert.
- **Not done, and deliberately:** nothing has been heard or seen outside the test harness. The
  developer said twice they would judge this interface visually once it existed; that judgement is
  what the whole plan was sequenced to make possible, and it has not happened yet.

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
| `src/Generate/Overtone/Units/EffectsStripComponent.h/.cpp` | The lower bar: positions six slots, paints the flow path |
| `src/Generate/Overtone/Units/EffectsStripConfig.h` | Left gutter, gutter width, path stroke, path colour keys |
| `src/Generate/Overtone/Units/HarmonicGlobalsComponent.h/.cpp` | The locked slot: Phase, Randomization, Harmonic count |
| `src/Generate/Overtone/Units/HarmonicGlobalsConfig.h` | Its panel key, column widths, label widths |
| `src/Tests/UnitTests/OvertoneCookTests.cpp` | The cook/tail split, randomization distribution, count truncation |
| `src/Tests/UnitTests/EffectsStripLayoutTests.cpp` | Slot positions, gutter arithmetic, path endpoints |
| `src/Tests/UnitTests/HarmonicGlobalsTests.cpp` | The three controls' wiring and ranges |
| `docs/human-documentation/src/Generate/Overtone/Units/EffectsStripComponent.md` | Mirrored design doc |
| `docs/human-documentation/src/Generate/Overtone/Units/HarmonicGlobalsComponent.md` | Mirrored design doc |

**Modified**

| File | Change |
|---|---|
| `src/Core/Parameters/ParameterConfigs.h` | Three new APVTS params under the frozen naming scheme |
| `src/Generate/Overtone/OvertoneEngine.h/.cpp` | Cooked arrays, dirty check, per-voice tail, count truncation |
| `src/Generate/Overtone/OvertoneComponent.h/.cpp` | Owns the chain; `resized()` gives it the lower region |
| `src/Graphics/Configs/ConfigKeys.h` | `EffectsStripType`, `HarmonicGlobalsType`, panel + colour keys |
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

- [x] **Tests first.** `src/Tests/UnitTests/OvertoneCookTests.cpp`, written and watched to fail
      before implementing. **The case list below is not the one this plan first wrote** — the
      original list asserted on `note.phases[h]`, which nothing outside the engine can read, and on
      two claims that turned out to be unobservable. The engine's contract of exposing no new
      *state* is kept; what was added instead is three pure statics, exactly the split
      `tunedSemitoneOffset()` already makes, so the rules are checked as arithmetic and the wiring
      through `processBlock()`:
  - [x] `wrappedPhaseCycles()` leaves a 0..1 value bit-identical, wraps above 1, and wraps a negative
        roll into the top of the range rather than leaving it negative.
  - [x] `cookedHarmonicVolume()` keeps a harmonic below the count and zeroes it at or above, at both
        ends of the range.
  - [x] `phaseRollCycles()` is exactly 0 at zero depth for every draw, and symmetric ±half a cycle at
        full depth — the symmetry claim tested as the mapping rather than as a sampled distribution,
        which is what taking the draw as an argument buys.
  - [x] Phase 180° with harmonic count 1 renders the exact negation of phase 0 — the whole path,
        parameter to audio, on the one signal where the claim is unambiguous.
  - [x] Randomization 0 makes two successive note-ons sound identical; randomization 100 % makes
        them differ. **Both notes must come from ONE engine** — see Known issues.
  - [x] Moving `randomize` does not disturb a note already sounding.
  - [x] Moving `count` **does** reach a note already sounding — the case that proves a re-cook is
        pushed into sounding voices at all. *(A phase change deliberately is not observable there;
        see Known issues.)*
- [x] Declare the three APVTS parameters in `ParameterConfigs.h` under the frozen naming scheme, and
      register them in `ParameterRegistry::createParameterLayout()`.
- [x] Add `Unit::Degrees` and `Unit::Percent` to `ParameterFormats`, with their two float factories.
- [x] Add the cooked arrays, `ChainInputs`, `chainInputsChanged()`, `recookArrays()` and
      `applyCookedArraysToActiveNotes()` to `OvertoneEngine`, called once per block from
      `processBlock()`.
- [x] Rewrite `noteOn()`'s array copy to read cooked arrays and apply the roll, and store the roll on
      the voice so a re-cook can re-apply it.
- [x] Seed the RNG in `prepareToPlay()` from a file-local fixed constant — no separate reset hook
      was needed, because preparing the engine *is* the reset.
- [x] `run_unit_tests.py` — all suites green, not just this one.
- [x] Add a null case with phase 90°, randomization 0 and count 64 (deterministic), approve its
      baseline, and confirm every **existing** null case is still bit-identical at RMS 0.000000 —
      all five were.
- [x] Commit.

---

## Chapter 2 — the locked slot component

`HarmonicGlobalsComponent` is the leftmost slot. It is a `PanelComponent` with a header carrying its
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

- [x] **Tests first.** `src/Tests/UnitTests/HarmonicGlobalsTests.cpp`, eight cases:
  - [x] Exactly three fields and three labels, and one field bound to each of the three parameters.
        Matched on each field's own parameter NAME rather than on child order — three fields built
        from one shared config differ only in which parameter each was handed, so a swapped pair
        compiles, draws and reads back perfectly and is wrong.
  - [x] Each control reads its parameter's current value on construction — posed *before* the
        component exists, which is the half a component refreshing only on its own callbacks fails.
  - [x] A parameter moving underneath the slot moves the field.
  - [x] Each field prints its own unit (`°`, `%`, and nothing at all for the count).
  - [x] Each field carries the range of the parameter it names, at both ends.
  - [x] The face is three columns, each a label directly above its value, none overlapping.
  - [x] **Every child is visible** — the case that carries the most weight, since PanelComponent
        hides a child sitting above its content top silently and a face laid out from
        `getLocalBounds()` passes every geometric check while losing its top row into the header.
        Verified by neutering the clamp and watching three cases fail.
  - [x] The slot declares no fixed size on either axis, so the strip decides its width.
  - *Not written:* the drag gesture itself. Turning mouse movement into a parameter write is
    `TextLabelDraggableComponent`'s contract and is covered where that widget is; re-testing it
    through every owner pins one behaviour in a dozen places, none of which fails first.
- [x] Add `HarmonicGlobalsType` to `ConfigKeys.h`, plus its panel, header, edge, widget and twelve
      colour keys.
- [x] Add `HarmonicGlobalsConfig.h` — **co-located** in `Generate/Overtone/Units/`, not in
      `Graphics/Configs/Units/`, because its component is specific to one generator; register it in
      `ConfigFactory` (getter + setter, following `OutputSectionConfig`'s registration verbatim).
- [x] Build `HarmonicGlobalsComponent`.
- [x] Add screenshot baselines and **look at them** before approving — two: the defaults, and every
      field at its widest string, since drawText clips rather than shrinking.
- [x] `check_comments.py` and `check_doc_links.py` both at 0.
- [x] Commit.

---

## Chapter 3 — the chain frame and the flow path

`EffectsStripComponent` is the bar itself. In this plan it holds the locked slot and **five grey "+"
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

**Contract once done.** `EffectsStripComponent` exposes slot bounds and nothing else. It does not
know what an insert *is* — plan 2 gives it children to hold. Keeping that boundary is what lets plan
2 be a plan about inserts rather than a plan about the bar.

### Checkboxes

- [x] **Tests first.** `src/Tests/UnitTests/EffectsStripLayoutTests.cpp`, seven cases. Most run
      against the pure static `slotBoundsIn()` and are **swept** across every width from the strip's
      minimum to 1400, not sampled at three: a tiling bug that only bites where the width divides
      unevenly is invisible at any convenient number.
  - [x] Six slots tile the content exactly — leftmost at the left gutter, rightmost on the content's
        right edge — at every width.
  - [x] Every gap between neighbours is exactly one gutter, at every width.
  - [x] No slot differs from another by more than a pixel. **This replaces "slot widths stay equal
        to each other"**, which is not achievable alongside exact tiling: six slots out of a width
        not divisible by six differ somewhere. What the pixel bound rules out is accumulated drift,
        which is what the original wording was after.
  - [x] A strip too narrow for its own gutters produces no negative rectangles — a layout pass runs
        before the first real `setBounds()`.
  - [x] The locked slot is at index 0, every other slot is right of it, and the strip has exactly
        **one child**: the five empty slots are painted, not built.
  - [x] The flow reaches the strip's top edge and turns up left of the first slot — the up-turn
        actually turns up. Its right end is the **last gutter**, not the rightmost slot's right
        edge; the authored arithmetic reserves no gutter there.
  - [x] Slot bounds follow a resize, and the tiling survives it.
- [x] Add `EffectsStripType` to `ConfigKeys.h` plus the padding key and four colour keys. **No panel
      key** — the strip derives `BaseComponent` and draws no box of its own, since it sits inside the
      generator's panel and holds six slots that each draw their own border.
- [x] Add `EffectsStripConfig.h` (co-located, like the locked slot's); register in `ConfigFactory`.
- [x] Build `EffectsStripComponent` with the locked slot plus five **painted** placeholders.
- [x] Point the locked slot's screenshot entries at the width the strip derives, closing the loose
      end Chapter 2 left.
- [x] Add screenshot baselines and **look at them**: the whole bar at the generator's width, and the
      same bar at half of it, where the derived division is doing visible work.
- [x] `check_comments.py` and `check_doc_links.py` both at 0.
- [x] Commit.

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

    effectsStrip->setBounds(bounds);   // whatever the top row did not take

    PanelComponent::resized();
```

The `PanelComponent::resized()` call must stay **last** — the existing comment explains why
(`updateChildVisibility()` hides children still sitting at y=0), and adding a fifth child makes that
ordering matter more, not less.

### Checkboxes

- [x] Add the `effectsStrip` member, construct it, `addAndMakeVisible`.
- [x] Give it the remaining bounds in `resized()`, before the base call.
- [x] Extend the generator screenshot baseline; **look at it** before approving. **There was no
      generator baseline to extend** — every entry in the suite renders one block in isolation, so
      one was created: `OvertoneComponent` at 1200 × 221, the size the editor hands the generator at
      the reference window. It is the only entry in the suite that photographs a composition, and it
      is what guards the vertical split, since the strip's height is stated nowhere.
- [x] Update `docs/structure.md` with the six new source files.
- [x] Write the two new mirrored docs under
      `docs/human-documentation/src/Generate/Overtone/Units/`, and update `OvertoneComponent.md` and
      `OvertoneEngine.md` for the second row and the cook/tail split.
- [x] Add the four glossary terms: **cooked arrays**, **per-voice tail**, **locked slot**,
      **insert slot**.
- [x] Update `docs/plugin-vision.md` §22.8, whose status line still said the lower panel was designed
      but not built.
- [x] `check_doc_links.py` at 0.
- [x] Commit.

---

## Known issues

*(Append anything found during implementation that is out of scope for this plan.)*

- The three-strand flow variant was offered and declined on visual-noise grounds before anything was
  on screen. If the single path reads as too plain, it is the documented next thing to try.
- ~~Component names are proposals from the planning session, not developer-chosen.~~ **Settled
  2026-09-05, before Chapter 2.** The locked slot is `HarmonicGlobalsComponent` (header "Global");
  the bar is `EffectsStripComponent`, with the `Harmonic` prefix dropped in the developer's own
  words: *"we already know it will act on harmonics from the fact it is part of the
  OvertoneGenerator."* Both plans were rewritten to match, and the naming rule that came out of it
  is now in `docs/conventions.md` under the component-naming rules.

**From Chapter 4, 2026-09-05.**

- **The plugin has never been heard or seen outside the test harness since any of this landed.** The
  screenshots are headless renders and the null tests are file comparisons; nothing here is evidence
  that the bar looks right in the running plugin, that the phase control sounds like a phase control,
  or that randomization is musically useful at any depth. That is the judgement the whole plan was
  sequenced to enable, and it is the first thing owed before plan 2 starts.
- **The ⅗ row split has not been judged against a populated lower row.** It was authored when the
  remainder was unused space and now decides the bar's height — nothing else states it. Frozen by
  instruction, so this is a note for the visual pass rather than a defect.
- **The generator baseline is the suite's only composition entry**, and it is worth knowing why that
  matters: every other entry renders one block alone, which is how the editor's own arithmetic once
  left two panels overlapping by 26 px with every component baseline green.

**From Chapter 3, 2026-09-05.**

- **The signal has no visible entry point at the right.** The authored arithmetic
  (`leftGutter + 6*slot + 5*gutter`) reserves a gutter on the **left only**, so the rightmost slot's
  right edge is the content's own edge and the flow's rightmost point is the gutter between slots 4
  and 5. It reads fine — the arrows say which way the signal moves — but "it enters here" is stated
  rather than shown. A right gutter would fix it and would change the slot width, so it is a
  geometry decision rather than a drawing one, and geometry is frozen.
- **"One continuous stroked path" became two paths.** A path carries no colour, and a gutter has to
  be dimmed when the slot feeding it is empty. The two are collinear and meet at slot edges, so it
  still reads as one gesture, and the up-turn is still part of the same path rather than a
  special-cased second glyph — which was the actual reason for wanting one path.
- **The run is drawn only in the gutters.** Everything it would cross is covered by a slot's own
  painting, so drawing it there would be invisible geometry — and under an empty slot, which is only
  an outline, it would put a line straight through the placeholder's middle.
- **Arrowheads are one per gutter rather than at a fixed spacing.** A fixed spacing puts most of them
  under a slot, where nothing can see them.
- **At half the generator's width the locked slot's labels clip** to "PH / RA / CO". That is the
  derived division working correctly at a width the plugin should never reach; the narrow baseline
  keeps it visible rather than blessing it.
- **Seven more feel values, authored and untuned**: `leftGutter` 24 and `gutterWidth` 22 (both from
  the design session), stroke 1.5, corner radius 6, arrow 5 × 4, placeholder plus 12.
- **The three-strand flow variant is still the documented next thing to try** if the single path
  reads as too plain. Nothing built here forecloses it: it is a change to `rebuildFlowPaths()` and
  two more colour keys.

**From Chapter 2, 2026-09-05.**

- **The header's decorative bars were not chosen at slot scale.** `HeaderComponent` fills whatever
  its title does not use with the house bar pattern. On a full panel that is a thin strip beside a
  long name; on a 175 px slot it is most of the header. It is the plugin's own style applied
  consistently and it has not been judged at this size — left as-is rather than special-cased,
  because suppressing it means adding an option to a component every panel shares.
- **Two places now restate the slot size as literals** — the two screenshot entries (through
  `lockedSlotWidth`/`lockedSlotHeight` in `ScreenshotTestRunner.cpp`) and `HarmonicGlobalsTests`'
  own constants. The strip that derives the real number does not exist yet; **point both at
  `EffectsStripConfig` in Chapter 3** rather than leaving three owners of one number.
- **Four feel values are authored and untuned**: `labelHeight` 14, `valueHeight` 18, `columnGap` 4,
  and the fields' font size 12, plus an 18 px header rather than the 20 the plan sketched. They fit
  a 76 px slot and are meant to be retuned once the strip is on screen.
- **The slot resolves a hover and a selected colour that nothing can reach.** `PanelConfig` requires
  both; the slot is not selectable and nothing hovers it as a whole. Harmless, but it is the same
  shape as the dead-key findings of 2026-09-04 — worth a decision when the other five slots, which
  *are* selectable, arrive.

**From Chapter 1, 2026-09-05.**

- **The chapter's test list could not be written as specified, and the replacement is better.** It
  asserted on `note.phases[h]`, which is private voice state with no accessor, and the codebase has
  no test-seam pattern to reach it with. Three pure statics were added to `OvertoneEngine` instead
  — `wrappedPhaseCycles()`, `cookedHarmonicVolume()`, `phaseRollCycles()` — following
  `tunedSemitoneOffset()`'s precedent exactly. This is a departure from the chapter's "exposes no
  new public surface at all"; the *state* half of that contract is intact (the cooked arrays are
  private and stay private), and only pure arithmetic was added.
- **"Changing `phase` retunes sounding notes" is true of the call and inaudible in the output.**
  `retuneHarmonics()` rebuilds a running harmonic's state from its own current amplitude and angle
  rather than from `note.phases` — which is exactly what stops a retune clicking. So a test
  asserting that a sounding note changes when phase moves would be asserting a bug, and harmonic
  count is what proves the push happens instead. Worth knowing before plan 4 designs a phase remap:
  **a phase insert will not be heard on a held note either**, only on the next one.
- **The cook's dirty check runs once per BLOCK, not per sample beside the tuning check.** It touches
  3 × 512 values and retunes every sounding voice, and every input to it is either a host parameter
  (block-granular through JUCE's VST3 wrapper regardless) or a domain-state entry written from the
  message thread — so per-sample would cost real work for no added resolution.
- **A fixed RNG seed means two freshly prepared engines draw the same first value.** Reproducibility
  is worth it — a null baseline needs the same notes to render the same samples — but a test
  comparing two note-ons has to take them from one engine, with the first note's release run out in
  between. The first version of that case compared two fresh engines and failed on correct
  behaviour.
- **Two files the "Files to be touched" table missed**, both unavoidable: `ParameterRegistry.cpp`
  (a declared parameter that is never registered does not exist) and `ParameterFormats.h/.cpp`
  (there was no degrees or percent unit). Re-read that table against Chapters 2–4 rather than
  trusting it.
- **A behaviour change that predates the chain and is now visible:** editing a harmonic bar while a
  note is held now changes that note, because the three arrays' version counters are cook inputs.
  Before this, the arrays were a note-on snapshot and an edit was inaudible until the next note.
  It follows from the design and is almost certainly what is wanted — but it is a change, and a
  large volume jump on a held note is a click by construction.
