# HarmonicGlobalsComponent

## Related docs
- Module doc: [`docs/human-documentation/src/Generate/Overtone/_module.md`](docs/human-documentation/src/Generate/Overtone/_module.md).
- The engine half of the same feature: [`docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md) — "The harmonic chain arrives as a shared cook plus a per-voice tail".
- The class this one is shaped after: [`docs/human-documentation/src/Graphics/Units/OutputSectionComponent.md`](docs/human-documentation/src/Graphics/Units/OutputSectionComponent.md).
- The parameters it is a view over: [`docs/human-documentation/src/Core/Parameters/ParameterConfigs.md`](docs/human-documentation/src/Core/Parameters/ParameterConfigs.md).
- The panel base it derives: [`docs/human-documentation/src/Graphics/Components/General/PanelComponent.md`](docs/human-documentation/src/Graphics/Components/General/PanelComponent.md).
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §22.8 "OvertoneGenerator — detailed design + per-oscillator harmonic-effects chain".

## Role
The harmonic chain's locked slot: three drag-to-edit fields for the controls that apply to every harmonic at once — phase, phase randomization, and how many harmonics survive the chain.

## Design reasoning

**It is the leftmost slot and therefore the LAST stage in signal order.** That is not the obvious arrangement and it was chosen against the obvious one. Two of the controls the slot was designed around are **per-note** rather than shared — randomization, and the deferred progressive phase offset — so they are unavoidably applied after everything the inserts do. Drawn first, the picture would claim a phase remap could reshape already-randomized phases, which it cannot, and the diagram would be lying about the one thing it exists to explain. *Accepted cost:* harmonic count truncates after the inserts, so a curve drawn over the harmonic axis spans the full axis even when few partials survive it.

**"Locked" is what the missing buttons say.** Every other slot in the strip carries a close button and a pop-out button; this one carries neither, because there is nothing to remove and nothing on its face needs more room than the face gives. The panel is otherwise styled exactly like its neighbours will be — it is deliberately *not* tinted differently, since being locked is already legible from the header.

**Three controls, not four.** A progressive per-note phase offset was cut during the design session, specifically so the developer could see whether the face gets cluttered before anything is added to it. Three columns at roughly 55 px are materially less cramped than four at 42, which is itself evidence for that instinct. **Do not add a fourth without asking** — the control is deferred, not forgotten.

**It owns no state, and that is the difference between this and the output module.** All three values are APVTS parameters and each field binds straight to one, so the slot never has to be told a parameter changed and reflects a preset load or a host automation lane with no refresh path of its own. The output module's two toggles are *domain state*, which has no push notification, so it has to poll a version counter through a watcher. Same-looking modules, opposite mechanisms — because the tier the values live in differs, not because the components do.

**Fixed on neither axis, which is a contract the strip depends on.** A slot's size is derived by the chain strip dividing what is left of the bar after its gutters. A slot declaring its own width would put two owners on one number and leave whichever ran last to win, so both the `PanelConfig` and `HarmonicGlobalsConfig` deliberately decline to state one — and a unit test asserts that, because nothing else would notice a fixed width being added later.

**Its config is co-located rather than shared.** `HarmonicGlobalsConfig` sits beside the component in `Generate/Overtone/Units/`, under the rule for a config whose component is specific to one generator: only the Overtone chain can hold a locked slot. `OutputSectionConfig` moved the *other* way in 2026-09-03 for the mirror-image reason — its module stopped being generator-specific — so the two configs live in different folders on purpose rather than by accident.

**Column edges are derived from the content width, not removed three times.** `(width * index) / 3` for each edge, rather than `removeFromLeft(width / 3)` three times: integer division would otherwise strand a pixel at the right and make the last column narrower than the first by one. The gap between neighbours is taken from the **inside** of their shared edges, so the three columns still tile the content exactly and the slot's outer inset stays its padding alone. That is the same shape `TuningComponent`'s row arithmetic uses, and for the same reason.

**Each column's pair is one vertically centred group.** Both rows are authored in pixels — type does not scale with a ratio, since a label and a readout need the height their font needs — so the slot's slack is a known gap above and below rather than something the value row silently absorbs when the slot is taller than its minimum. The two heights together imply the slot's minimum comfortable height: header + padding × 2 + labelHeight + valueHeight.

**Labels are abbreviated on purpose.** "RANDOM" rather than "RANDOMIZE", "COUNT" rather than "HARMONICS". `drawText` clips with an ellipsis rather than shrinking, so a label that does not fit is a label that silently loses its end — the same failure that cost the cent field its unit in 2026-08-24, which is why one of this component's two screenshot baselines poses every field at its widest string.

**One widget key styles all three fields, and one styles all three labels.** They differ only in which parameter each is handed, which is per-instance content rather than style — the same argument that gives the output module's mute and invert toggles one shared key.

## Open questions / friction with Plugin-vision

- **The header's decorative bars were not chosen for this size.** `HeaderComponent` fills whatever a header's title does not use with its house bar pattern. On a full panel that is a thin strip beside a long name; on a 175 px slot it is most of the header. It is the plugin's own style applied consistently, and it has not yet been judged at slot scale — flagged for the visual pass rather than pre-emptively special-cased, since suppressing it would mean adding an option to a component every panel shares.
- **The header reads "Global" in title case**, matching the plugin's only two other headers (`"Overtone Generator"`, `"Modulation"`) rather than the all-caps its own field labels use. One string in `ConfigFactory` if that is the wrong call.
- **Four feel values are authored and untuned**: `labelHeight` 14, `valueHeight` 18, `columnGap` 4, and the fields' font size 12. They were picked to fit a 76 px slot with an 18 px header and are meant to be retuned once the strip is on screen.
- **Whether the slot needs a hover or selected rendering at all** is undecided. It resolves both colour roles because `PanelConfig` requires them, and neither is reachable today: the slot is not selectable and nothing hovers it as a whole.

## Reference

- `HarmonicGlobalsComponent(ConfigKeys::HarmonicGlobalsType key, ParameterRegistry& registry)` — resolves `key`'s config, passes its panel key up to `PanelComponent`, and builds three label-over-field columns bound to the three locked-slot parameters. Every parameter lookup is dereferenced immediately, so an unregistered ID fails here rather than drawing a slot wired to nothing. Throws if `key` was never registered.
- `void resized()` — lays the three columns out inside `getContentBounds()`, clamped to `getContentTop()`, then chains `PanelComponent::resized()` **last**. The clamp is load-bearing rather than defensive here, because this panel has a header: a child placed above that Y is hidden silently, with no error.
- `std::optional<ConfigKeys::EdgeType> getPaddingKey() const` — the slot's own padding, overriding the `PanelConfig`'s. A panel's padding is the gap below its header strip and is shared by every panel; this one is the slot's own layout number and lives beside its row heights.
- `juce::Rectangle<int> columnAt(juce::Rectangle<int> content, int index) const` *(private)* — column 0, 1 or 2, with half the gap removed from each shared edge. Edges derived from the content width so no pixel is stranded.
- `void layoutColumn(juce::Rectangle<int>, TextLabelStaticComponent&, TextLabelDraggableComponent&)` *(private)* — places one label-over-value pair as a vertically centred group.
- `const HarmonicGlobalsConfig& config` / `ParameterRegistry& registry` *(private)* — the registry is held so it outlives the fields built from it, and is unread after construction.
- Six children *(private)*: `phaseLabel` / `randomizeLabel` / `countLabel` and `phaseField` / `randomizeField` / `countField`.

**Config** — `HarmonicGlobalsConfig`, in `src/Generate/Overtone/Units/HarmonicGlobalsConfig.h`: `panelKey`, `valueKey`, `descriptorKey`, `labelHeight`, `valueHeight`, `columnGap`, `paddingKey`. No fixed-size fields, deliberately.

## Source files

**Documents this file:**
- [`src/Generate/Overtone/Units/HarmonicGlobalsComponent.h`](src/Generate/Overtone/Units/HarmonicGlobalsComponent.h)
- [`src/Generate/Overtone/Units/HarmonicGlobalsComponent.cpp`](src/Generate/Overtone/Units/HarmonicGlobalsComponent.cpp)
- [`src/Generate/Overtone/Units/HarmonicGlobalsConfig.h`](src/Generate/Overtone/Units/HarmonicGlobalsConfig.h)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/General/PanelComponent.h`](src/Graphics/Components/General/PanelComponent.h)
- [`src/Graphics/Units/OutputSectionComponent.h`](src/Graphics/Units/OutputSectionComponent.h)
- [`src/Core/Parameters/ParameterConfigs.h`](src/Core/Parameters/ParameterConfigs.h)
- [`src/Tests/UnitTests/HarmonicGlobalsTests.cpp`](src/Tests/UnitTests/HarmonicGlobalsTests.cpp)
