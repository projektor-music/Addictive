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
