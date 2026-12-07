# MixerEngine

Generators sum per voice into slots and slots reach the channels through send levels, because the matrix is per voice; it touches only the slots and channels in use, since the unused ones would otherwise cost a quarter of the CPU.

## Channel strips

A voice's mono channel becomes stereo per voice through gain, width and pan, so a generator stays mono and its stereo comes from the output cell.

Strips carry no EQ, as `docs/plugin-vision.md` §4.2 settles.

## AM and RM

Slots multiply after their generators render, since generators are unaffected by AM and RM, in the order `MixerTopology` gives, as M4 in `docs/plugin-vision.md` §6.2 settles.

## Unison

A cell of count above 1 replaces its base send with copies, whose modulators read the base render, and a slot heard only through copies skips its base render.

## PM and FM

A voice with a live PM or FM cell renders slot by slot in topological order, since a destination's generators need their modulator first, and a voice without one keeps the whole-voice path.

## Feedback

Slots in a cycle render one sample at a time, since M4 in `docs/plugin-vision.md` §6.2 has a feedback edge read the previous sample.

- 2026-11-09: a full PM cell went from 5 to 20 radians and a full FM cell from one to four fundamentals, because 100% sounded like half of Serum 2's range and the developer wants large ranges; rejected: 2x, 8x and a ±400% amount on the old scale.

## 2026-12-05 — amount curves and self cells

- PM and FM cells reach their full depth (20 radians, four fundamentals) on the fourth power of the amount, the curve Serum 2's PD was measured to use, chosen by the developer over Vital's square curve at 20 or 38 radians and over the old linear scale.
- A self cell scales its feedback to 1.2π radians on the square of the amount, as Serum 2's PD (Self) was measured to, because the 20 radians of a cross cell turned feedback into noise from 10 % up.
- An FM cell on the diagonal runs as PM, since true FM feeding itself stalls into DC once it deviates by more than one fundamental.

## Unison styles, spacing and spread (2026-12-05)

- Copies pan hard left and right alternately up the detune range at Spread 100, because Serum 2 and Vital both do and the old pan by detune position measured 5 to 8 dB narrower.
- The pan law is equal power at unity in the centre, so widening a unison no longer drops it 3 dB the way the balance law did.
- Blend now runs as in the references, 0 the middle copy or pair alone and 100 every copy equal, and the developer chose that for both styles over keeping the old direction.
- Standard weighs the middle copy or pair against the rest, and Tight keeps the old taper by distance from the middle, flipped to the new Blend direction.
- Spacing's Exponential and Inv. Exponential are the square and the quarter sine Serum 2's Exp and Inv were measured to be, and Random draws from a seeded generator only when chosen, so other spacings leave the sequence alone.

Tight unison got its original pan (flat left to sharp right on the balance law) and its original Blend direction back on 2026-12-06, after the developer heard the 2026-12-05 Tight as essentially identical to Standard.

Since 2026-12-07 a full PM cell is Serum 2's measured 16π radians and a full FM cell deviates by the same number of fundamentals, because the developer found FM from a sine into a saw changed nothing and PM moved only above 80 %, which is not the range other synths have.

Since 2026-12-07 every cell, PM and FM included, reaches its depth on the square of the amount, because the developer found the quartic left a saw nearly unchanged below 64 % and too little of the knob above it; the cubic was rejected.
