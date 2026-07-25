# Units — module doc

## Related docs
- [`docs/human-documentation/src/Graphics/_module.md`](docs/human-documentation/src/Graphics/_module.md) — why `Units/` is a top-level sibling at all: composition (built from other Components/Units) vs. `Components/`'s primitives.
- [`docs/human-documentation/src/Graphics/Components/_module.md`](docs/human-documentation/src/Graphics/Components/_module.md) — the "no settled pattern for drag-to-edit widgets" and Panel-inheritance-vs-composition tensions that Units sit downstream of.
- [`docs/human-documentation/src/Graphics/Units/PresetBrowserComponent.md`](docs/human-documentation/src/Graphics/Units/PresetBrowserComponent.md), [`docs/human-documentation/src/Graphics/Units/TuningComponent.md`](docs/human-documentation/src/Graphics/Units/TuningComponent.md) — the two per-file docs for this subsystem.
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §7 "Preset System" → "Randomization (OPEN)" — added during this documentation session; the undesigned future feature `PresetBrowserComponent`'s unused `registry` field is groundwork for.
- [`docs/glossary.md`](docs/glossary.md) — **Config**, **Key** terms.

## Role
`src/Graphics/Units/` composites — built from multiple `Components/`/`Units/` — and, distinctly, the layer where generic UI widgets get wired to actual named domain concepts (specific audio parameters, specific preset behavior), not just arranged on screen.

## Design reasoning

**A Unit is where audio-parameter wiring to named domain concepts actually happens — not just component composition.** [`TuningComponent`](docs/human-documentation/src/Graphics/Units/TuningComponent.md) doesn't just arrange five [`TextLabelDraggableComponent`](docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md)s; its constructor resolves *specific* parameters by ID from [`ParameterRegistry`](docs/human-documentation/src/Core/Parameters/ParameterRegistry.md) (`ParameterConfigs::octaveID`, `::semitoneID`, ...) and wires each to a specific child. A `TextLabelDraggableComponent` itself only knows about a generic `juce::RangedAudioParameter&` — it has no idea it's "the octave field." That translation from generic widget to named domain meaning is a Unit-level responsibility, not a `Components/`-level one.

**Internal layout-proportion math stays a component-internal implementation detail, not part of the config-driven "style surface" — a deliberately drawn boundary, not an oversight.** `TuningComponent::resized()` hardcodes its own arrangement math (ratios, gaps) as local constants rather than [`TuningConfig`](docs/human-documentation/src/Graphics/Configs/Units/TuningConfig.md) fields, even though Plugin-vision §9 describes skins exposing the "full config surface." This was confirmed during this documentation session as a genuine scope boundary: colors/fonts/named sizes/outline geometry belong in config because they're things a skin should be able to restyle, but the internal proportional math of how a Unit lays out its own children is not considered part of that surface — promoting it into config was explicitly not wanted, seen as adding complexity (positional-editing-via-config) without a clear need. Distinguish this from the *font-height* gaps found elsewhere (`Components/_module.md`), which are real, confirmed omissions from the style surface — this is a boundary decision about what the style surface even includes.

## History & evolution

**The `Components/` vs `Units/` split originated as a folder-scale decision, not the domain-wiring definition this doc leads with.** It emerged "pretty much immediately once we started on the `TuningComponent`" — the moment the first composite existed, primitives and composites were sharing one folder, and "quickly it would be a 100+ file folder with just everything if it kept going." So the *original* cut was **primitive-vs-composite**, a pure organization decision to stop `Graphics/` becoming one giant flat folder. The sharper "a Unit is where generic widgets get bound to named audio parameters" criterion (the Role/Design reasoning above) is a **later rationalization** — accurate about what Units turned out to be, but written during the 2026-07-04 human-doc grill, well after the folder existed, and not why it was created. Present the scale motive as the origin and the domain-wiring definition as an after-the-fact sharpening.

**A this-repo invention with no pre-history.** The old GitHub repo's `Graphics/` was flat and had no `TuningComponent`; the split has no existence before 2026-06-27. (Consistent with the pre-repo era generally: `Graphics/` predates the DSP work, but the composite/primitive distinction is new to this codebase.)

**Both Units derive `BaseComponent` directly, with no `BaseUnit` intermediate** (2026-07-09, resizes plan Chapter 1). The shared fixed-size contract (`isResizable()`/`getFixedWidth()`/`getFixedHeight()`, forwarded to config) is what lets Units participate in `layoutRow()`-managed rows; a dedicated `BaseUnit` was an explicit grilling decision *against*, not an omission. The `BaseComponent` hierarchy itself was born from the resizes work — its *need* was identified while designing resizes (uniform is-resizable query, default-size-from-config), then built in the 2026-07-05 component-manager plan (see [`docs/human-documentation/src/Graphics/Components/BaseComponent.md`](docs/human-documentation/src/Graphics/Components/BaseComponent.md)). See each Unit's own doc for how it applies this.

## Open questions / friction with Plugin-vision

- ~~**[`PresetBrowserComponent`](docs/human-documentation/src/Graphics/Units/PresetBrowserComponent.md)'s `registry` field is unused speculative groundwork...**~~ **Resolved
  2026-07-04**: the unused `ParameterRegistry* registry` field/parameter was removed from
  `PresetBrowserComponent`'s constructor (`docs/plans/2026-07-04_state-color-config-refactor.md`
  Phase 3.1) — it was speculative groundwork for a **randomization system** with no existing design
  (see `docs/plugin-vision.md` §7's "Randomization (OPEN)" subsection). No call site passed a real
  registry pointer, so this is a pure signature simplification. Re-add once the randomization system
  is actually designed, per that same posture as `resizable`-style groundwork elsewhere.

## Reference

- **`src/Graphics/Units/`**: `PresetBrowserComponent` (purely compositional, draws nothing itself), `TuningComponent` (composes children *and* draws its own outline, the only Unit with a colour of its own today).

## Source files

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/BaseComponent.h`](src/Graphics/Components/BaseComponent.h)
- [`src/Graphics/Components/BaseComponent.cpp`](src/Graphics/Components/BaseComponent.cpp)
- [`src/Core/Parameters/ParameterRegistry.h`](src/Core/Parameters/ParameterRegistry.h)
- [`src/Core/Parameters/ParameterRegistry.cpp`](src/Core/Parameters/ParameterRegistry.cpp)
- [`src/Graphics/Units/PresetBrowserComponent.h`](src/Graphics/Units/PresetBrowserComponent.h)
- [`src/Graphics/Units/PresetBrowserComponent.cpp`](src/Graphics/Units/PresetBrowserComponent.cpp)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.h`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.h)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp)
- [`src/Graphics/Units/TuningComponent.h`](src/Graphics/Units/TuningComponent.h)
- [`src/Graphics/Units/TuningComponent.cpp`](src/Graphics/Units/TuningComponent.cpp)
- [`src/Graphics/Configs/Units/TuningConfig.h`](src/Graphics/Configs/Units/TuningConfig.h)
