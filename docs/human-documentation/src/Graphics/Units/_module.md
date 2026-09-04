# Units — module doc

## Related docs
- [`docs/human-documentation/src/Graphics/_module.md`](docs/human-documentation/src/Graphics/_module.md) — why `Units/` is a top-level sibling at all: composition (built from other Components/Units) vs. `Components/`'s primitives.
- [`docs/human-documentation/src/Graphics/Components/_module.md`](docs/human-documentation/src/Graphics/Components/_module.md) — the "no settled pattern for drag-to-edit widgets" and Panel-inheritance-vs-composition tensions that Units sit downstream of.
- [`docs/human-documentation/src/Graphics/Units/PresetBrowserComponent.md`](docs/human-documentation/src/Graphics/Units/PresetBrowserComponent.md), [`docs/human-documentation/src/Graphics/Units/TuningComponent.md`](docs/human-documentation/src/Graphics/Units/TuningComponent.md), [`docs/human-documentation/src/Graphics/Units/ParameterPopupComponent.md`](docs/human-documentation/src/Graphics/Units/ParameterPopupComponent.md), [`docs/human-documentation/src/Graphics/Units/OutputSectionComponent.md`](docs/human-documentation/src/Graphics/Units/OutputSectionComponent.md) — the four per-file docs for this subsystem.
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §7 "Preset System" → "Randomization (OPEN)" — the undesigned future feature that [`PresetBrowserComponent`](docs/human-documentation/src/Graphics/Units/PresetBrowserComponent.md)'s since-removed `registry` field was groundwork for.
- [`docs/glossary.md`](docs/glossary.md) — **Config**, **Key** terms.

## Role
`src/Graphics/Units/` composites — built from multiple `Components/`/`Units/` — and, distinctly, the layer where generic UI widgets get wired to actual named domain concepts (specific audio parameters, specific preset behavior), not just arranged on screen.

## Design reasoning

**A Unit is where audio-parameter wiring to named domain concepts actually happens — not just component composition.** [`TuningComponent`](docs/human-documentation/src/Graphics/Units/TuningComponent.md) doesn't just arrange five [`TextLabelDraggableComponent`](docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md)s; its constructor resolves *specific* parameters by ID from [`ParameterRegistry`](docs/human-documentation/src/Core/Parameters/ParameterRegistry.md) (`ParameterConfigs::octaveID`, `::semitoneID`, ...) and wires each to a specific child. A `TextLabelDraggableComponent` itself only knows about a generic `juce::RangedAudioParameter&` — it has no idea it's "the octave field." That translation from generic widget to named domain meaning is a Unit-level responsibility, not a `Components/`-level one.

**A Unit need not be laid out by a parent — one is positioned instead (2026-08-25).** [`docs/human-documentation/src/Graphics/Units/ParameterPopupComponent.md`](docs/human-documentation/src/Graphics/Units/ParameterPopupComponent.md) is the first Unit that is not placed by an owner's `resized()`: it is created on demand, parented to the top-level component and given bounds directly, so it escapes the clipping of whatever panel the control it was raised from sits in. That does not make it a different kind of thing — it still composes children and binds them to a named parameter, which is the definition above — but it does mean its config's fixed size is read by the *raiser* rather than by a layout pass, and both axes are expected to be set where most components leave them flexible.

**Internal layout-proportion math stays a component-internal implementation detail, not part of the config-driven "style surface" — a deliberately drawn boundary, not an oversight.** `TuningComponent::resized()` hardcodes its own arrangement math (ratios, gaps) as local constants rather than [`TuningConfig`](docs/human-documentation/src/Graphics/Configs/Units/TuningConfig.md) fields, even though Plugin-vision §9 describes skins exposing the "full config surface." The developer confirmed this as a genuine scope boundary (2026-07-04): colours, fonts, named sizes and outline geometry belong in config because a skin should be able to restyle them, but the internal proportional math of how a Unit lays out its own children is not part of that surface — promoting it was explicitly not wanted, as it adds positional-editing-via-config complexity with no clear need. **Distinguish this from the font-height gaps** in `Components/_module.md`, which are real omissions from the style surface; this one is a boundary decision about what the surface includes at all.

**A Unit is shared across oscillator types, which is what pulled the output module in here (2026-09-03).** [`OutputSectionComponent`](docs/human-documentation/src/Graphics/Units/OutputSectionComponent.md) was built inside `Generate/Overtone/Units/` because the overtone generator was the only thing that had one. It was never overtone-specific: it is level, mute and polarity, which every oscillator type has. The developer's own framing — *"keep in mind this module is shared between all oscilators, and actually should be moved to graphics/units for this reason"* — is the criterion, and it is the same one this doc's Role already states from the other direction: a Unit binds generic widgets to **named domain concepts**, and "this oscillator's output level" is a concept no oscillator type owns alone.

Its config moved to `Graphics/Configs/Units/` rather than travelling beside it, which reverses the rule it was originally placed under. `conventions.md` keeps configs for generator-specific Units next to their components specifically to keep plugin-specific data out of the reusable library; a component that has just been declared part of that library no longer qualifies for the exception. [`HarmonicEditorConfig`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditorConfig.md) and [`WaveformDisplayConfig`](docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayConfig.md) stay co-located, for the original reason, unchanged.

## History & evolution

**The `Components/` vs `Units/` split originated as a folder-scale decision, not the domain-wiring definition this doc leads with.** It emerged "pretty much immediately once we started on the `TuningComponent`" — the moment the first composite existed, primitives and composites were sharing one folder, and "quickly it would be a 100+ file folder with just everything if it kept going." So the *original* cut was **primitive-vs-composite**, a pure organization decision to stop `Graphics/` becoming one giant flat folder. The sharper "a Unit is where generic widgets get bound to named audio parameters" criterion (the Role and Design reasoning above) is a **later rationalization**: accurate about what Units turned out to be, but articulated well after the folder existed, and not why it was created. The scale motive is the origin; the domain-wiring definition is an after-the-fact sharpening of it.

**A this-repo invention with no pre-history.** The old GitHub repo's `Graphics/` was flat and had no `TuningComponent`; the split has no existence before 2026-06-27. (Consistent with the pre-repo era generally: `Graphics/` predates the DSP work, but the composite/primitive distinction is new to this codebase.)

**Both Units derive `BaseComponent` directly, with no `BaseUnit` intermediate** (2026-07-09, resizes plan Chapter 1). The shared fixed-size contract (`isResizable()`/`getFixedWidth()`/`getFixedHeight()`, forwarded to config) is what lets Units participate in `layoutRow()`-managed rows; a dedicated `BaseUnit` was an explicit grilling decision *against*, not an omission. The `BaseComponent` hierarchy itself was born from the resizes work — its *need* was identified while designing resizes (uniform is-resizable query, default-size-from-config), then built in the 2026-07-05 component-manager plan (see [`docs/human-documentation/src/Graphics/Components/BaseComponent.md`](docs/human-documentation/src/Graphics/Components/BaseComponent.md)). See each Unit's own doc for how it applies this.

## Open questions / friction with Plugin-vision

*(None currently open.)*

## Reference

- **`src/Graphics/Units/`**: `PresetBrowserComponent` (purely compositional, draws nothing itself), `TuningComponent` (composes children *and* draws its own outline), `ParameterPopupComponent` (composes four children, draws its own fill and outline, and is positioned rather than laid out), `OutputSectionComponent` (derives `PanelComponent` rather than `BaseComponent`, and is the first Unit here bound to **domain state** rather than to APVTS parameters alone), `MusicalScaleComponent` (bound *entirely* to domain state, with no APVTS parameter at all — and the first Unit whose config deliberately authors no row height, because its rows are a division that has to match a sibling's).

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
- [`src/Graphics/Units/OutputSectionComponent.h`](src/Graphics/Units/OutputSectionComponent.h)
- [`src/Graphics/Units/OutputSectionComponent.cpp`](src/Graphics/Units/OutputSectionComponent.cpp)
- [`src/Graphics/Configs/Units/OutputSectionConfig.h`](src/Graphics/Configs/Units/OutputSectionConfig.h)
