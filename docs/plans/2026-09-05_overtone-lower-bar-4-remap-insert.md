# Overtone lower bar — 4 of 4: the remap insert

## This is the active plan

The **fourth and last** of a four-plan set written in one grilling session on 2026-09-05. Plans 1, 2
and 3 are all finished; their files stay in `docs/plans/` awaiting the developer's own manual
archiving.

## Status

**FINISHED 2026-09-06.** All four chapters implemented, tested and committed in one session, on the
developer's instruction to run the whole plan unattended. Left in `docs/plans/` for their own manual
review and archiving.

- **Chapter 1 — the curve model: DONE.** `RemapCurve`, five per-block domain-state entries, ten unit
  cases. The registry gained `EntryDeclaration::defaultActiveCount` along the way; see that chapter.
- **Chapter 2 — the insert: DONE.** `RemapInsert`, registered as `Type::Remap = 1`; eight unit cases;
  a seventh null case (`remap_overtone.xml`) with the other six bit-identical.
- **Chapter 3 — the engine's Nyquist fix: DONE.** The early exit is a full scan; `isAudibleNow`
  gained the Nyquist half it never needed before. Six unit cases; all seven null cases bit-identical.
- **Chapter 4 — the editor: DONE.** `RemapEditorComponent` + config + config keys, `createEditor()`
  wired through the library, eight unit cases, three screenshot baselines,
  `WaveformReconstruction.h`'s clause rewritten and §22.8 marked accepted.
- **Suites at the close:** unit all pass, screenshots all pass, all seven null cases bit-identical.
  `tests/audio/overtone_aliasing_tests.json` still fails by design -- it needs a hand-flipped
  `frequencyOffsetAliasingEnabled`, unchanged by this plan.
- **Owed: a manual look and listen.** Nothing here has been heard or seen outside the test harness.
  See Known issues for the two specific things a headless pass cannot answer.
- **The X-axis decision is answered: LOGARITHMIC**, `t = log2(h) / log2(512)`, confirmed by the
  developer 2026-09-06. Half the editor's width covers harmonics 1..22.
- **No drift found** against the codebase as the plan describes it, with one correction recorded in
  Chapter 2 below (the ratio target's neutral value).

---

## What this builds

The demo's harmonic effect: a drawable curve over the harmonic axis that shapes any of volume, phase
and ratio, each with its own 0–100 % depth. §22.8 calls it "a strong demo/V1 candidate" and the
developer named it as the insert the demo requires.

It also closes two things the codebase has been carrying comments about since before it existed — one
by fixing it and one by deliberately not.

---

## Decisions this plan inherits

From the 2026-09-05 grilling session; full reasoning in `docs/plugin-vision.md` §22.8.

- **The curve is index-domain, not a transfer function.** X is the harmonic axis, Y is what that
  harmonic receives. This is a **different shape** from §22.6's Remap *modulator*, which reshapes an
  incoming modulation value (X = value in, Y = value out). Same word, unrelated curves — say so in the
  class comment, because the collision will mislead someone.
- **Segmented representation**: N control points with a per-segment bend, reusing `EnvelopeCurve`.
  Chosen over a freehand 512-point array because X is then normalised 0..1 and needs **no resampling
  when the locked slot changes the harmonic count**, because it serializes as a handful of numbers
  rather than 512, and because `EnvelopeCurve`'s stated purpose is that the painted line and the
  applied values call the same arithmetic. The freehand option's expressive advantage — per-harmonic
  detail like combs — is covered by §22.8's separate "combs" candidate insert.
- **The curve modifies, it does not replace.** Volume is multiplied, phase is offset, ratio is
  multiplied. Replacement was rejected because at full depth on volume it discards the harmonic
  editor's spectrum entirely, making two controls compete for one job.
- **Depth is a lerp**: `result = lerp(original, modified, depth)`, so 0 % is always neutral.
- **The computed waveform view is knowingly left wrong** under ratio remapping, with **no indicator**.

---

## Files to be touched

**Created**

| File | What it is |
|---|---|
| `src/Generate/Overtone/Inserts/RemapInsert.h/.cpp` | The effect: curve evaluation and the three target ops |
| `src/Generate/Overtone/Inserts/RemapCurve.h/.cpp` | The curve model: points, bends, `valueAt()` |
| `src/Generate/Overtone/Units/RemapEditorComponent.h/.cpp` | The floating editor: draw, drag, add/remove points |
| `src/Generate/Overtone/Units/RemapEditorConfig.h` | Axis insets, point radius, grid, curve stroke |
| `src/Tests/UnitTests/RemapCurveTests.cpp` | Curve arithmetic, monotonic X, point insert/delete |
| `src/Tests/UnitTests/RemapInsertTests.cpp` | The three target ops, depth lerp, neutrality |
| `src/Tests/UnitTests/OvertoneNyquistTests.cpp` | The non-monotonic-ratio fix |
| `docs/human-documentation/src/Generate/Overtone/Inserts/RemapInsert.md` | Mirrored doc |
| `docs/human-documentation/src/Generate/Overtone/Units/RemapEditorComponent.md` | Mirrored doc |

**Modified**

| File | Change |
|---|---|
| `src/Core/Parameters/DomainStateConfigs.h` | The curve entry (points × lanes, variable `activeCount`) |
| `src/Generate/Overtone/OvertoneEngine.cpp` | `computeActiveHarmonicCount()` stops early-exiting |
| `src/Generate/Overtone/WaveformReconstruction.h` | Its "deliberately not handled" clause is now wrong |
| `src/Generate/Overtone/Inserts/HarmonicInsertType.h` | Remap joins the library |
| `docs/plugin-vision.md` §22.8 | Mark the known limitation as accepted rather than pending |

---

## Chapter 1 — the curve model

`RemapCurve` is the arithmetic, kept free of graphics for the same reason `WaveformReconstruction` and
`EnvelopeCurve` are: the drawn line and the applied values must not be able to disagree.

**State.** One domain-state entry with **three lanes** per element — `x`, `y`, `shape` — using the
registry's existing stride support, and a variable `activeCount` for how many points are live. The
registry documents that case explicitly: *"a curve using 8 of a possible 16 points"*. Max points is an
authored constant; 16 is a sensible start.

Domain state rather than APVTS, for the same reason the three harmonic arrays are: it is array data,
not a control a producer automates. The per-target **depths** are the automatable surface, and they
already exist from plan 2.

**Evaluation.** `valueAt(float t)` for `t` in 0..1 finds the bracketing pair of points and asks
`EnvelopeCurve` for the bend between them. Invariants worth stating as contract:

- Points are kept **sorted by x**, and the first and last are pinned to x = 0 and x = 1, so `valueAt()`
  is total on 0..1 with no special cases at the ends.
- A dragged point cannot pass its neighbours; it clamps.
- `valueAt()` is pure and thread-safe, because the cook calls it from the audio thread.

### Checkboxes

- [x] **Tests first.** `src/Tests/UnitTests/RemapCurveTests.cpp`:
  - [x] A two-point curve at shape `linear` interpolates linearly; endpoints are exact.
  - [x] `valueAt()` is total and finite for t in 0..1 at every shape in `EnvelopeCurve`'s range.
  - [x] Dragging a point past a neighbour clamps rather than reordering.
  - [x] Inserting and deleting points preserves sorted order and the pinned endpoints.
  - [x] The curve round-trips through serialization, including `activeCount`.
  - [x] *Added:* a malformed entry — unsorted, unpinned, over-long — still reads as a total curve.
- [x] Declare the domain-state entry with three lanes and a variable active count.
- [x] Build `RemapCurve`.
- [x] Commit.

**Two things this chapter decided that the plan did not state.**

**It is FIVE entries, one per block, not one.** The active count is a per-entry number, so two blocks
sharing an entry could not hold curves of different lengths — which is required, since two remaps can
be placed at once and a block's state belongs to the block. Separate entries also give each block its
own version counter.

**`EntryDeclaration` gained `defaultActiveCount`.** `resetToDefault()` had nothing else to restore a
count from, so it restored the *element* count — right for every fixed-length entry and wrong for the
first variable-length one, which would come back from a reset with sixteen live points instead of two.
Negative means "all of them", so no existing declaration changed. The rejected alternative was
defaulting the curve to a full sixteen evenly-spaced points, which needs no registry change and makes
a fresh editor open on fifteen handles the user has to clear first.

---

## Chapter 2 — the insert

`RemapInsert` implements `HarmonicInsert`. It supports all three targets, so no face toggle is greyed.

**The three operations**, applied to the cooked arrays and then lerped by that target's depth:

```cpp
    const float t = harmonicToCurvePosition(h);   // 0..1, see the open decision below
    const float c = curve.valueAt(t);

    // volume: a drawable harmonic-domain filter
    cooked.volume[h] = lerp(cooked.volume[h], cooked.volume[h] * c, depthVol);

    // phase: a per-harmonic offset, in cycle fractions to match the engine's convention
    cooked.phase[h]  = wrap01(lerp(cooked.phase[h], cooked.phase[h] + c, depthPhs));

    // ratio: stretches or compresses the harmonic series into inharmonicity
    cooked.ratio[h]  = lerp(cooked.ratio[h], cooked.ratio[h] * ratioMultiplier(c), depthRat);
```

**Neutral points differ per target**, and that is fine because depth handles neutrality: at depth 0
every target is untouched regardless of the curve. A flat curve at `c = 1` is neutral for volume and
ratio, and a flat curve at `c = 0` is neutral for phase. The **default curve shape** should be flat at
whichever value is neutral for the target most users reach for first — volume — so a freshly placed
remap at full depth does nothing audible until the curve is actually drawn.

`ratioMultiplier(c)` maps the curve's 0..1 into a musically useful multiplier range rather than
straight through, since `ratio *= 0` would collapse every partial onto DC. An exponential map centred
so that mid-curve is unity (e.g. one octave either way) is the sensible default; pin the exact range
when the tests are written and state it in the header as a units contract.

**Open sub-decision — confirm before building the editor.** How does harmonic index map onto the
curve's 0..1 X axis?

- **Logarithmic** *(recommended)* — harmonics 1..16 get roughly half the editor's width. Low harmonics
  carry most of the perceived timbre, and a linear axis gives harmonic 1 the same 0.2 % of the width as
  harmonic 511. A drawn low-pass shape also lands where a user expects it.
- **Linear** — simpler, and the curve's X position corresponds directly to harmonic number, which is
  easier to reason about when the point of the patch *is* a specific harmonic.

This changes both the editor's axis and the meaning of every stored curve, so it cannot be changed
later without invalidating saved presets. Answer it before Chapter 3.

### Checkboxes

- [x] Confirm the X-axis mapping above. **LOGARITHMIC**, confirmed 2026-09-06.
- [x] **Tests first.** `src/Tests/UnitTests/RemapInsertTests.cpp`:
  - [x] Depth 0 on all three targets is a bit-exact no-op.
  - [x] A flat curve at the neutral value is a no-op at **any** depth, per target.
  - [x] Volume: a curve falling to 0 at the top silences high harmonics and leaves low ones untouched.
  - [x] Phase: the offset is added per harmonic and wraps into 0..1.
  - [x] Ratio: a non-unity curve produces non-integer ratios (the thing nothing in the plugin could do
        before), and mid-curve is exactly unity.
  - [x] Depth 50 % lands exactly halfway between original and fully-applied, per target — volume and
        ratio only. Phase is excluded and the case says why: its operation wraps, so half of a full
        offset is genuinely not the midpoint of the wrapped result.
  - [x] *Added:* the axis mapping itself, and the description the face reads.
- [x] Build `RemapInsert`; register it in `HarmonicInsertType`.
- [x] `run_unit_tests.py` green; add a null case with remap on volume, and confirm existing cases
      unchanged.
- [x] Commit.

**The ratio target's neutral value: the plan contradicted itself, and the checkbox won.** The prose
above says "a flat curve at `c = 1` is neutral for volume and ratio"; the paragraph after it specifies
an exponential map "centred so that mid-curve is unity", and the test list says "mid-curve is exactly
unity". The **centred** map was taken — `ratioMultiplier(c) = exp2(2c - 1)`, an octave either way —
for a reason independent of which sentence came first: ratio remapping is bipolar, and in a curve
editor the thing a user reads as "no change" is the middle of the box, not its ceiling. The
consequence is accepted rather than hidden: the stored default curve sits at volume's neutral, so a
fresh remap at full RATIO depth transposes up an octave. It is inaudible in practice, because all
three depths default to zero.

**`create()` now takes the registry and the block.** An effect with bulk state resolves its own
per-block entry at construction, since `resolve()` hashes a string and can never run on the audio
thread.

**`ChainInputs` gained five curve version counters.** Nothing else in the cook's dirty check would
notice a curve edit, so the editor would have moved a line and changed no sound.

**The null fixture's domain-state blobs are hand-authored in JUCE's own base64**, which is not
standard base64 — a `<byteCount>.` prefix and a bit-packed non-standard alphabet. Standard base64
decodes to nothing, the entry silently defaults, and the render comes back identical to init with no
error printed anywhere. Recorded in `lessons.md`.

---

## Chapter 3 — the engine's Nyquist fix

A ratio-targeting curve is the first thing in the plugin that can make ratios **non-monotonic in h**,
and `computeActiveHarmonicCount()` early-exits at the first harmonic above Nyquist
(`OvertoneEngine.cpp:214-235`). Its own comment names this exact moment:

> *"Safe to stop at the first miss rather than scanning the rest only while the ratios are
> non-decreasing in h — which the defaults are, and which nothing can yet break. See the declaration:
> the remap insert is what ends this assumption."*

**The fix is not "scan all 512 and drop the count."** That count is `readSample()`'s per-sample loop
bound, and inflating it to 512 would make every high note pay for 512 harmonics of work when twenty are
audible — a real per-sample regression traded for a retune-time correctness problem.

**The fix is: scan all 512 at retune time, return highest-audible + 1.** Retune-time cost only,
`readSample()`'s bound unchanged in the common case, and the per-harmonic `isAudibleNow` path that
zeroes a silenced harmonic's state already exists in `retuneHarmonics()` — so gaps in the middle are
already handled correctly and cost nothing extra per sample.

The comment quoted above must be rewritten in the same commit. It will otherwise describe an
assumption that no longer holds and an early exit that no longer exists.

### Checkboxes

- [x] **Tests first.** `src/Tests/UnitTests/OvertoneNyquistTests.cpp`:
  - [x] With monotonic default ratios, the returned count is identical to the old early-exit result —
        the no-regression case, and the one that protects existing null baselines. The old
        implementation is kept in the test file, because the assertion cannot be made against code
        that no longer exists.
  - [x] *Added:* the same, under a constant offset and a locked fundamental — the one place the old
        order assumption was already broken.
  - [x] With a ratio curve putting harmonic 5 above Nyquist and harmonic 6 below it, harmonic 6 still
        sounds and harmonic 5 is silent.
  - [x] The returned count equals highest-audible + 1, not 512, for a high note.
  - [x] A note whose fundamental is itself above Nyquist produces silence, not undefined behaviour.
- [x] Rewrite `computeActiveHarmonicCount()` and its comment.
- [x] Confirm **every existing null case is still bit-identical** — with monotonic ratios this change
      must be a pure refactor. All seven pass at RMS diff 0.000000.
- [x] Commit.

**This chapter's premise above was wrong on one point, and it was the load-bearing one.** The text
says the per-harmonic `isAudibleNow` path "already exists" so gaps in the middle are already handled.
It does not handle them: `isAudibleNow` tested `frequencyOffsetAliasingEnabled || frequency > 0`,
which is about **negative** frequencies. The Nyquist half had never needed to exist, because the early
exit made everything below the count below Nyquist by construction. Allowing gaps without extending it
would have left harmonics running above Nyquist — aliasing, and breaking the sine-sign recovery in
`retuneHarmonics()`, whose premise is that a magnitude below Nyquist puts the angle inside (-pi, pi).

`isAudibleNow` therefore gained the Nyquist test, and **it and the count now call one shared
`isBelowNyquist()`** — that sharing is the load-bearing part, not a tidy-up: two predicates that could
disagree would put a harmonic inside the bound and leave it unzeroed.

**The rule was also split out as a public pure static, `audibleHarmonicCount()`**, the way
`wrappedPhaseCycles()` and `cookedHarmonicVolume()` already are. The count is otherwise unreachable
from a test: it is private and takes a private nested type.

---

## Chapter 4 — the editor, and the limitation we are keeping

`RemapEditorComponent` is the curve editor, opened in a floating window by the slot's pop-out button.
It is the reason plan 3 exists: at 182 px a 512-point axis gets 0.36 px per harmonic; in a floating
window it gets a usable width.

**Interaction**, following the plugin's existing modifier ruleset (§10) rather than inventing one:

- Drag a point to move it (clamped between its neighbours; endpoints move only vertically).
- Drag a segment between points to bend it — the same gesture `AhdsrGraphComponent` already uses for
  `EnvelopeCurve` shapes. **Read that component and match it**; two different bend gestures for one
  shared arithmetic would be a defect.
- Double-click to add a point, right-click a point to remove it.
- Ctrl for fine drag, via `Constants::ctrlFineDragRatio`, which is plugin-wide.

**The limitation being kept, deliberately.** `WaveformReconstruction` places every partial at an
integer FFT bin, so once remap writes a non-integer ratio the **computed** waveform view draws a
waveform the plugin is not producing. The developer chose to leave this wrong and **not** to show an
indicator, having been shown the alternative (replace the inverse FFT with direct recurrence summation,
~1.05 M multiply-adds per reconstruction, exact for any ratio). The measured waveform view remains
exact, because it measures real output.

`WaveformReconstruction.h`'s class comment currently ends:

> *"Nothing in the plugin can currently write a non-integer ratio, so the reconstruction is exact
> today; the first feature that can write one has to revisit this."*

That becomes **false** the moment this plan ships and must be rewritten in the same commit — to say the
picture is knowingly wrong under ratio remapping, that the measured view is the exact one, and that
this was a decision rather than an oversight. Left as it stands, a future session reads it as a bug
someone forgot and "fixes" a thing that was chosen.

### Checkboxes

- [x] **Tests first.**
  - [x] Dragging a point updates domain state and the curve redraws from it (not from a local copy).
  - [x] Double-click adds a point at the clicked position; right-click removes it; the endpoints
        cannot be removed.
  - [x] The editor reflects a curve changed underneath it (preset load), not just its own edits.
  - [x] The bend gesture produces the same shape values as `AhdsrGraphComponent`'s for the same drag.
  - [x] *Added:* a double-click on an existing handle adds nothing; a drag on empty space moves
        nothing; an anchor round-trips a stored shape.
- [x] Build `RemapEditorComponent` and its config; wire the editor factory. **Not
      `createExpandedEditor()`** — that seam never existed, as plan 3 already recorded. It is
      `InsertLibrary::createEditor()`, which gained a registry, a watcher and a BLOCK index: an
      effect's bulk state is per block, and handing the editor only a type would have left all five
      slots editing one curve.
- [x] Screenshot baselines: default curve, an edited curve, a bent curve. **Not "mid-bend"** — a
      bend is a stored shape rather than a drag state, so the pose is a bent curve rather than a
      photograph taken during a gesture, which is not takeable.
- [x] Rewrite `WaveformReconstruction.h`'s "deliberately not handled" clause.
- [x] Update §22.8: the known limitation is now **accepted**, not pending.
- [x] Update `docs/structure.md`, both mirrored docs, `docs/glossary.md` (**remap insert** vs **remap
      modulator** — the collision needs a glossary entry precisely because the words are identical).
- [x] `check_comments.py` and `check_doc_links.py` at 0.
- [x] Commit.

**The first screenshot baseline caught a real bug before it was approved, and no test would have.**
The border was stroked LAST, over everything. Both endpoints are pinned to x = 0 and x = 1 and the
default curve is flat at y = 1, so the curve and two of its three handles land exactly on the plotting
rectangle — and a freshly opened editor rendered as an empty blue box with no curve in it at all.
Every value was correct; only looking at the picture found it. The border now paints first.

**`ShippingInsertLibrary::createEditor()` had to move out of its header.** It constructs a real UI
component, and `OvertoneEngine` includes that header, so an inline definition would have put the whole
widget library behind the audio engine. That is what `HarmonicInsertType.cpp` now exists for.

---

## Known issues

*(Append anything found during implementation.)*

- **Two things a headless pass cannot answer, both owed a manual look.** Whether the curve editor
  READS — handle contrast against the curve, whether the grid competes with the line, whether the
  fill at 0.18 is too strong — and whether the drag *feels* right, particularly the bend, which
  inherits the envelope graph's response curve without that response having been tuned against a
  harmonic axis. The screenshot baselines pin that the picture has not changed, never that it was
  right to begin with.
- **The default pose is a flat line along the very top edge**, because volume's neutral is 1. It is
  correct and it is not much to look at. The alternative was making a fresh remap non-neutral on the
  target most users reach for first, which was the worse trade — but if the empty-looking default
  turns out to read as broken, the neutral-level lines are the place to fix it, not the default.
- **Nothing in the editor says which target a curve is driving.** With three depths and one curve, a
  user can draw a shape that happens to be neutral for the target they are actually using and not
  notice. The three neutral-level lines are the mitigation; whether that is enough belongs to the
  interface-approval gate.
- **`EffectsStripConfig.h` has no mirrored doc**, where every other file under `src/` does. Found
  while adding `RemapEditorConfig.md` next to it; pre-dates this plan and was left alone rather than
  folded into it.

- The computed waveform view is knowingly wrong under ratio remapping, with no indicator. Recorded here
  and in `WaveformReconstruction.h` so it reads as a decision. Direct recurrence summation is the
  documented fix if it is ever wanted.
- `docs/deferred.md` holds the phase-advance control cut from the locked slot; it is a candidate for
  whatever plan follows this set.
