# MixConfigs

The mixer's ids, ranges and defaults in one place: every slot feeds channel 1 by default, and generator N cables into slot MN.

## 2026-12-05 — runningMode

- `runningMode()` is the one place deciding that an FM cell on the diagonal runs as PM, so the engine and the cell's menu cannot disagree.

## Unison style and spacing (2026-12-05)

- `UnisonStyle` and `UnisonSpacing` are their own Enum[64] entries rather than new lanes of `mix_unison`, because a changed stride resets the whole entry on loading an older preset.
- The Blend default is 80, because Blend now runs the references' way and Vital's default is 80.

On 2026-12-06 unison Detune became a percentage of a new per-cell Range entry (1 to 48 semitones, default 1), so a stored 20 keeps its old 20-cent sound under Range 1.
