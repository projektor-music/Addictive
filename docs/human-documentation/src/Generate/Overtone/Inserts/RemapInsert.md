# RemapInsert

## Related docs
- [`docs/human-documentation/src/Generate/Overtone/Inserts/_module.md`](docs/human-documentation/src/Generate/Overtone/Inserts/_module.md) — the folder's shared reasoning
- [`docs/human-documentation/src/Core/Curve/DrawableCurve.md`](docs/human-documentation/src/Core/Curve/DrawableCurve.md) — the curve this applies
- [`docs/human-documentation/src/Generate/Overtone/Inserts/HarmonicInsert.md`](docs/human-documentation/src/Generate/Overtone/Inserts/HarmonicInsert.md) — the interface it implements
- [`docs/human-documentation/src/Generate/Overtone/Inserts/HarmonicInsertType.md`](docs/human-documentation/src/Generate/Overtone/Inserts/HarmonicInsertType.md) — the library it is registered in

## Role
The harmonic effect the plugin ships: a drawn curve over the harmonic axis, shaping any of volume,
phase and ratio, each at its own depth.

## Design reasoning

**The curve modifies, it never replaces.** Volume is multiplied, phase is offset, ratio is multiplied.
Replacement — the curve *becomes* the spectrum — was considered and rejected: at full depth on volume
it discards whatever the harmonic editor holds, leaving two controls competing to decide one thing.

**The three targets have three different neutral values, and that is deliberate.** A flat curve at 1
leaves volume alone (it multiplies), one at 0 leaves phase alone (it offsets), and one at 0.5 leaves
ratio alone (it maps exponentially, centred). Depth is what makes the disagreement harmless: every
target is untouched at depth 0 whatever the curve says, and a freshly placed effect has all three
depths at zero. The stored default sits at *volume's* neutral because volume is what a remap is
reached for first — see
[`docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md`](docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md).

**The plan's own prose contradicted itself here and the checkbox won.** One paragraph said "a flat
curve at c = 1 is neutral for volume *and ratio*"; the next specified an exponential ratio map
"centred so that mid-curve is unity", and the test list said "mid-curve is exactly unity". The
centred map was taken, for a reason independent of which sentence came first: ratio remapping is
**bipolar** — a drawn curve should be able to stretch the series *and* compress it — and in a curve
editor the thing a user reads as "no change" is the middle of the box, not its ceiling. An
octave either way, so `ratioMultiplier(c) = exp2(2c - 1)`.

**`exp2` rather than `pow`**, because `exp2(0)` is exactly 1. A flat curve drawn through the middle of
the editor has to leave the harmonic series bit-identical, not nearly so.

**Straight-through was never an option for ratio.** A curve value of 0 would multiply every partial
onto DC.

**The axis is logarithmic.** `t = log2(h) / log2(512)`, so an octave of harmonics is a constant slice
of the width and harmonics 1..22 get the left half of the editor. The rejected alternative was linear,
where harmonic 1 would occupy 0.2 % of the width and any drawn low-pass shape would collapse into the
leftmost pixel — the low partials are where the timbre lives, so they are where the drawing room has
to be. The developer confirmed this on 2026-09-06.

**This mapping is baked into every saved curve.** A stored point at x = 0.5 means "harmonic 22" and
nothing else; changing the mapping silently reinterprets every preset. That is why it was answered
before the insert was built rather than during the editor.

**A target at exactly zero depth is SKIPPED, not lerped by zero.** The chain walk only skips a *block*
when all three depths are zero, so a remap driving phase alone still runs over the volume and ratio
arrays — and anything but a bit-identical pass-through there would move every recorded null baseline.
The lerp is exact at zero anyway, but the phase target also wraps, and a stored phase of exactly 1.0
would come back as 0.0. Skipping is what makes the guarantee unconditional.

**The curve is read from domain state on every `apply()` rather than cached as a member.** It is live
state that an editor and a preset load both rewrite; a cached copy would apply whatever shape existed
when the engine was constructed. The read is 48 relaxed atomic loads and a repair pass — no
allocation — and the cook runs at most once per block.

**Nothing else notices a curve edit, so the engine had to be told about it.** `ChainInputs` gained one
version counter per block. Without it the editor would move a line and nothing would be heard until
some unrelated parameter changed, which reads as a broken control rather than as a caching bug.

**It reuses `OvertoneEngine::wrappedPhaseCycles()` rather than reimplementing it**, and the `.cpp`
takes an include on the engine to do so. That is the lesser of two evils: every recorded null baseline
was made with *that* implementation of the rule, and two copies of phase arithmetic that merely ought
to agree is exactly the class of bug this codebase keeps one implementation of shared arithmetic to
avoid. The include sits in the `.cpp`, so the interface still knows nothing about the engine.

**None of the block's five generic parameters is claimed.** The curve is the control. A name in
`parameterNames` would put a depth-shaped control on the compact face driving nothing.

**It is the first thing in the plugin that can write a non-integer ratio**, which has two consequences
neither of which lives here: the engine's Nyquist count was written against an assumption this ends,
and the *computed* waveform view places every partial at an integer FFT bin and is therefore knowingly
wrong under ratio remapping. The measured view stays exact, because it measures real output.

## History & evolution

**Created 2026-09-06**, as the second chapter of the remap's build-out and the first effect ever
registered in the insert library.

**The library shipped empty for one day on purpose.** A planning session had proposed a small
parameter-free `Scatter` insert so a slot could be seen occupied a plan earlier; the developer
rejected it outright — the remap is the effect the demo requires, and adding a second type to shorten
a feedback gap was not a trade to make.

**`HarmonicInsertTypeInfo::create()` gained a registry and a block index** in the same change. An
effect with bulk state has to resolve its own per-block entry at construction, because `resolve()`
hashes a string and can never run on the audio thread. The alternative — handing an insert the
registry at `apply()` time — puts the resolve on the audio thread or a second lookup table between
the two.

## Open questions / friction with Plugin-vision

- **`hasExpandedEditor` is true while `createEditor()` still returns nullptr.** The editor is the last
  chapter of this build-out; until then the slot's pop-out button opens nothing.
- **The sixteen-point ceiling and the octave-either-way ratio range are both authored**, not measured.
  Neither can be widened later without reinterpreting saved curves.
- **§22.8's "combs" candidate covers what a segmented curve cannot** — per-harmonic detail, every
  other partial. That is a different effect, not a limitation of this one.

## Reference

- `RemapInsert(const DomainStateRegistry&, int)` — resolves that block's curve entry. Message thread.
- `apply(...)` — audio thread; allocation-free. Skips any target at exactly zero depth.
- `displayName()` / `describe()` — type-level facts. All three targets, an expanded editor, no generic
  parameters.
- `harmonicToCurvePosition(int)` — `log2(h) / log2(512)`. Exact at both ends.
- `ratioMultiplier(float)` — `exp2(2c - 1)`: an octave down at 0, exactly unity at 0.5, an octave up
  at 1.
- `remappedVolume/Phase/Ratio(...)` — the three operations as pure statics, so each is testable as
  arithmetic rather than inferred from rendered audio.

## Source files

**Documents this file:**
- [`src/Generate/Overtone/Inserts/RemapInsert.h`](src/Generate/Overtone/Inserts/RemapInsert.h)
- [`src/Generate/Overtone/Inserts/RemapInsert.cpp`](src/Generate/Overtone/Inserts/RemapInsert.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/Curve/DrawableCurve.h`](src/Core/Curve/DrawableCurve.h)
- [`src/Generate/Overtone/Inserts/HarmonicInsertType.h`](src/Generate/Overtone/Inserts/HarmonicInsertType.h)
- [`src/Generate/Overtone/OvertoneEngine.h`](src/Generate/Overtone/OvertoneEngine.h)

## 2026-09-10 — The effect draws its own compact preview

`paintPreview()` and `previewWatchIds()` are what the slot's preview band shows for a placed remap,
and `describe()` hands both to the face.

It is deliberately **not** a shrunken `RemapEditorComponent`: that component owns handles, hit
testing and a grid, none of which mean anything at 176 × 75. What the two must agree on is the
SHAPE, and they do because both sample `RemapCurve::valueAt()`.

Sampled once per pixel column rather than once per control point, so a curve with two points and one
with sixteen are drawn by the same code path and neither is a special case.

`previewPointFor()` is split out of the painter so the mapping is assertable without a `Graphics`,
the same split every other rule with a right answer in this codebase makes. It spans the band's
first and last pixel COLUMN rather than its geometric edges, so the curve's two ends sit inside the
band instead of being half-clipped by their own stroke.

The colour, thickness and fill opacity are read from the same `RemapEditorConfig` the expanded
editor uses, so the compact picture and the big one are styled from one registration rather than
from two that merely ought to match. That is the only reason a graphics include appears in this
effect's `.cpp` — nothing on its audio path touches a config.


**Phase Cycles (2026-10-29).** With its block's toggle on, the phase offset is not wrapped but reported as an onset in whole cycles and the start phase moves back by it, because the developer wants dispersion-like onsets where harmonics start up to ten of their own cycles late; off keeps today's wrapped phase exactly.

**Preview inside its frame (2026-10-29).** The preview's curve and fill are plotted 2 px below the outline's top and 1 px above its bottom, so a curve at either extreme stays inside the frame; the outline itself does not move (developer).
