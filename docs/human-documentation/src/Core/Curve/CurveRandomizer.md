# CurveRandomizer

Draws and nudges a drawable curve held in a curve entry, shared by the Remap insert, the LFOs and the Mod Wheels so one curve draw serves every component that owns a curve.

A drawn curve holds two to eight points so a roll reads as a shape rather than as noise, and it goes through DrawableCurve's own mutators so the curve invariants the audio thread relies on always hold.
