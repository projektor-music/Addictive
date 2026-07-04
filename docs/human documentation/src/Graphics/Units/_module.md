# Units — module doc

## Related docs
- [`../_module.md`](../_module.md) — why `Units/` is a top-level sibling at all: composition (built from other Components/Units) vs. `Components/`'s primitives.
- [`../Components/_module.md`](../Components/_module.md) — the "no settled pattern for drag-to-edit widgets" and Panel-inheritance-vs-composition tensions that Units sit downstream of.
- [`PresetBrowserComponent.md`](PresetBrowserComponent.md), [`TuningComponent.md`](TuningComponent.md) — the two per-file docs for this subsystem.
- [`docs/Plugin-vision.md`](../../../../Plugin-vision.md) §7 "Preset System" → "Randomization (OPEN)" — added during this documentation session; the undesigned future feature `PresetBrowserComponent`'s unused `registry` field is groundwork for.
- [`docs/glossary.md`](../../../../glossary.md) — **Config**, **Key** terms.

## Role
`src/Graphics/Units/` composites — built from multiple `Components/`/`Units/` — and, distinctly, the layer where generic UI widgets get wired to actual named domain concepts (specific audio parameters, specific preset behavior), not just arranged on screen.

## Design reasoning

**A Unit is where audio-parameter wiring to named domain concepts actually happens — not just component composition.** `TuningComponent` doesn't just arrange five `TextLabelDraggableComponent`s; its constructor resolves *specific* parameters by ID from `ParameterRegistry` (`ParameterConfigs::octaveID`, `::semitoneID`, ...) and wires each to a specific child. A `TextLabelDraggableComponent` itself only knows about a generic `juce::RangedAudioParameter&` — it has no idea it's "the octave field." That translation from generic widget to named domain meaning is a Unit-level responsibility, not a `Components/`-level one.

**Internal layout-proportion math stays a component-internal implementation detail, not part of the config-driven "style surface" — a deliberately drawn boundary, not an oversight.** `TuningComponent::resized()` hardcodes its own arrangement math (ratios, gaps) as local constants rather than `TuningConfig` fields, even though Plugin-vision §9 describes skins exposing the "full config surface." This was confirmed during this documentation session as a genuine scope boundary: colors/fonts/named sizes/outline geometry belong in config because they're things a skin should be able to restyle, but the internal proportional math of how a Unit lays out its own children is not considered part of that surface — promoting it into config was explicitly not wanted, seen as adding complexity (positional-editing-via-config) without a clear need. Distinguish this from the *font-height* gaps found elsewhere (`Components/_module.md`), which are real, confirmed omissions from the style surface — this is a boundary decision about what the style surface even includes.

## Open questions / friction with Plugin-vision

- **`PresetBrowserComponent`'s `registry` field is unused speculative groundwork for an undesigned future feature — flagged for removal now, re-add once designed.** It takes `ParameterRegistry* registry = nullptr`, stored but never read (`TuningComponent`'s registry use is the contrasting case: mandatory, and immediately consumed). Investigating why surfaced that this was speculative groundwork for a **randomization system** with no existing design — see the new "Randomization (OPEN)" subsection added to `docs/Plugin-vision.md` §7 during this documentation session, capturing per-component randomization modes, parameter locks, and component-specific vocab (e.g. a global modulator header needing "reassign modulators" vs "randomize assignments" vs "load random presets" as distinct modes) that a `ParameterRegistry` pointer might eventually serve. **Decision (not yet executed as a code change)**: delete the unused field/parameter now rather than leave it as unconsumed groundwork, and re-add it once the randomization system is actually designed — tracked here as an issue, not fixed in this documentation session.

## Reference

- **`src/Graphics/Units/`**: `PresetBrowserComponent` (purely compositional, draws nothing itself), `TuningComponent` (composes children *and* draws its own outline, the only Unit with a colour of its own today).
