# TuningComponent

## Related docs
- [`docs/human-documentation/src/Graphics/Units/_module.md`](docs/human-documentation/src/Graphics/Units/_module.md) — the audio-parameter-wiring characteristic this file is the reference example for, and the internal-layout-math-stays-internal boundary decision.
- [`docs/human-documentation/src/Graphics/Configs/Units/TuningConfig.md`](docs/human-documentation/src/Graphics/Configs/Units/TuningConfig.md) — the config this pairs with; the one Unit config with a colour field of its own.
- [`docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md) — the generic widget this wires to specific named parameters.
- [`docs/human-documentation/src/Graphics/Units/PresetBrowserComponent.md`](docs/human-documentation/src/Graphics/Units/PresetBrowserComponent.md) — the sibling Unit with an unused, speculative registry pointer — the contrasting case to this file's mandatory, consumed reference.

## Role
Composes five [`TextLabelDraggableComponent`](docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md)/[`TextLabelStaticComponent`](docs/human-documentation/src/Graphics/Components/General/TextLabelStaticComponent.md) pairs (octave, semitone, cent, coarse pitch, frequency offset) and wires each to a specific named parameter resolved from [`ParameterRegistry`](docs/human-documentation/src/Core/Parameters/ParameterRegistry.md) — the reference example of a Unit's "generic widget → named domain concept" responsibility (see `_module.md`).

## Design reasoning

**`registry` is a mandatory constructor reference, consumed immediately — the contrasting case to [`PresetBrowserComponent`](docs/human-documentation/src/Graphics/Units/PresetBrowserComponent.md)'s unused optional pointer.** `TuningComponent` cannot be constructed without real parameters to resolve (`ParameterConfigs::octaveID` etc.), so a mandatory reference is correct here; this is not the same kind of gap as `PresetBrowserComponent`'s speculative field (see `_module.md` and `PresetBrowserComponent.md`).

**Internal layout math is hardcoded, deliberately kept out of [`TuningConfig`](docs/human-documentation/src/Graphics/Configs/Units/TuningConfig.md).** This is the concrete example behind `_module.md`'s "internal layout stays internal" boundary — colors/fonts/sizes belong in config, but a Unit's own child-arrangement math was explicitly decided not to become config-editable, to avoid the added complexity of positional editing via config for no clear current need.

**Refined 2026-08-07 into a sharper line: a *ratio* is structure and stays local; a *distance* is spacing and moved to the box model.** Converting this unit split the old constant set in two. `gap` — one number serving as outer inset, row spacing and inter-column spacing at once — is **gone**, replaced by [`EdgeConfig`](docs/human-documentation/src/Graphics/Configs/Shared/EdgeConfig.md) keys: `TuningComponent_Padding` on the unit, and a margin on each child. `middleRatio`, `descriptorRatio` and `fieldRatio` stayed, because they describe how the unit *divides itself*, which no amount of spacing config can express. The developer's call, and the reason it is worth stating: the old boundary ("internal layout stays internal") was too coarse to answer where a margin belongs.

**`resized()` now contains no spacing arithmetic at all.** Children tile their column exactly; every gap between them is two adjacent margins meeting, and every outer inset is the unit's padding plus one child margin. That was the developer's stated acceptance test for the whole box-model design, and this is the second component to meet it.

**The right column's descriptor/field pairs split unevenly, and that is a deliberate response to the `textHeight` clamp.** `fieldRatio = 0.6` gives the draggable value 60% of each pair, the descriptor above it 40%. With `textHeight` now a maximum capped by the content box, an even split left the value's font capped far below its authored 18 — four elements stacked in a 60px unit leave every box short. **Rejected alternative: raising the unit's `fixedHeight`.** The developer's ruling was explicit — *"do increase height of the draggable components within the 60 pixels"* — so the room comes out of the descriptors, which are secondary information, rather than out of the unit's footprint, which other layout depends on.

**Known consequence, accepted:** the right column's descriptors therefore render at a visibly smaller font than the left column's, since three rows and four elements cannot both fit the same 58px at the same size. This is structural, not a bug to chase.

**A second consequence: the visible separation between the columns grew.** `middleGap` is now additional separation *on top of* ordinary widget spacing, because the two innermost children each contribute a margin as well. The authored 10 renders as 14.

**Derives [`BaseComponent`](docs/human-documentation/src/Graphics/Components/BaseComponent.md) directly (2026-07-09, resizes plan Chapter 1) — there is deliberately no `BaseUnit` intermediate.** The migration gives the unit the shared `isResizable()`/fixed-size contract so it can participate in `layoutRow()`-managed rows: the old `static constexpr defaultWidth/defaultHeight` host hints moved into `TuningConfig` as `fixedWidth`/`fixedHeight` (absolute pixel constants authored against the 1300×700 reference), the two `getFixedWidth()`/`getFixedHeight()` overrides forward to the config (`isResizable()` itself is derived from these, non-virtual, since resizes plan §4.2), and the constructor ends with `applyFixedSizeFromConfig()` so the fixed size is established before any parent's `layoutRow()` first reads it. Deliberately says nothing about how the unit composes its own children — the `Units/` composition-vs-inheritance question stays open (see the resizes plan's Known Issues).

## History & evolution

**`TuningComponent` is the first composite, and it created the `Units/` folder by existing** (see [`docs/human-documentation/src/Graphics/Units/_module.md`](docs/human-documentation/src/Graphics/Units/_module.md)'s History — the primitive/composite split emerged the moment this component did).

**Redesigned from proportional to stacked, key-based layout (`a7d2200`, 2026-07-01).** The original (`00dbac6`, 2026-06-27) laid out five `DraggableTextLabel` children with *proportional widths*. The redesign (a) introduced `TextLabelStaticComponent`/[`TextLabelStaticConfig`](docs/human-documentation/src/Graphics/Configs/Components/TextLabelStaticConfig.md) as a **new widget specifically for the field descriptors** — the first consumer to force "a label that is only a label" out of the draggable one (the `TextLabel` → `TextLabelStatic`/`TextLabelDraggable` split), (b) moved to a stacked layout, and (c) converted to key-based construction (`ConfigKeys::TuningType`).

**Fixed sizes migrated out of the component into the config (`a21a62e`/`e1ec39f`, 2026-07-09).** `TuningComponent::defaultWidth`/`defaultHeight` (200/60) were deleted and became `TuningConfig` `fixedWidth`/`fixedHeight` — absolute pixel constants authored against the 1300×700 reference resolution. The direction of travel is the point: the component stops being the source of truth for its own size, and the config becomes it. This paired with the `BaseComponent` migration (Design reasoning above; `e1f7a47`/`d21e90c`, same day, verified visually inert at 24/24 screenshots 0.00% diff), which gave the unit the shared `isResizable()`/fixed-size contract and made `applyFixedSizeFromConfig()` the constructor's last step.

## Reference

Every member of `TuningComponent`, one line each:

- `TuningComponent(ConfigKeys::TuningType key, ParameterRegistry& registry)` — mandatory registry reference; resolves the octave/semitone/cent/coarsePitch/frequencyOffset parameters and builds all ten child components; ends with `applyFixedSizeFromConfig()` (must come after the children exist — `setSize()` fires `resized()` immediately).
- `~TuningComponent() override` — empty; default member teardown.
- `void paint(juce::Graphics&) override` — draws one outline around the whole unit (`config.getOutlineKey()`) — the one visual element this Unit draws itself, beyond composing children.
- `void resized() override` — takes `getContentBounds()` (inside the unit's padding), splits it into two columns via `middleRatio` and `middleGap`, delegates to `layoutLeftColumn()`/`layoutRightColumn()`. No spacing arithmetic.
- `getFixedWidth()` / `getFixedHeight()` `const override` — the `BaseComponent` contract (`std::optional<int>` since resizes plan §4.2), each a one-line forward to the matching `TuningConfig` field (these replaced the old `static constexpr defaultWidth/defaultHeight` host hints, 2026-07-09). No `isResizable()` override any more — `BaseComponent::isResizable()` is non-virtual, derived from these two.
- `const TuningConfig& config` *(private)* — resolved style/key data.
- `ParameterRegistry& registry` *(private)* — mandatory, immediately consumed (contrast with `PresetBrowserComponent`'s unused optional pointer).
- `std::unique_ptr<TextLabelDraggableComponent> octave`, `semitone`, `cent`, `coarsePitch`, `frequencyOffset` *(private)* — the five bound-parameter fields.
- `std::unique_ptr<TextLabelStaticComponent> octaveLabel`, `semitoneLabel`, `centLabel`, `coarsePitchLabel`, `frequencyOffsetLabel` *(private)* — the five descriptor labels.
- `void layoutLeftColumn(juce::Rectangle<int> bounds)` *(private)* — lays out octave/semitone/cent with each descriptor beside its field; three rows tiling `bounds`, split horizontally by `descriptorRatio`. Renamed from `drawLeftComponent` on 2026-08-07 — its own doc comment already noted it drew nothing, and its signature changed anyway.
- `void layoutRightColumn(juce::Rectangle<int> bounds)` *(private)* — lays out coarsePitch/frequencyOffset with each descriptor *above* its field; two pairs tiling `bounds`, split vertically by `fieldRatio` in the field's favour. Renamed from `drawRightComponent`, same reasoning.

## Source files

**Documents this file:**
- [`src/Graphics/Units/TuningComponent.h`](src/Graphics/Units/TuningComponent.h)
- [`src/Graphics/Units/TuningComponent.cpp`](src/Graphics/Units/TuningComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/BaseComponent.h`](src/Graphics/Components/BaseComponent.h)
- [`src/Graphics/Components/BaseComponent.cpp`](src/Graphics/Components/BaseComponent.cpp)
- [`src/Core/Parameters/ParameterRegistry.h`](src/Core/Parameters/ParameterRegistry.h)
- [`src/Core/Parameters/ParameterRegistry.cpp`](src/Core/Parameters/ParameterRegistry.cpp)
- [`src/Graphics/Units/PresetBrowserComponent.h`](src/Graphics/Units/PresetBrowserComponent.h)
- [`src/Graphics/Units/PresetBrowserComponent.cpp`](src/Graphics/Units/PresetBrowserComponent.cpp)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.h`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.h)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp)
- [`src/Graphics/Components/General/TextLabelStaticComponent.h`](src/Graphics/Components/General/TextLabelStaticComponent.h)
- [`src/Graphics/Components/General/TextLabelStaticComponent.cpp`](src/Graphics/Components/General/TextLabelStaticComponent.cpp)
- [`src/Graphics/Configs/Components/TextLabelStaticConfig.h`](src/Graphics/Configs/Components/TextLabelStaticConfig.h)
- [`src/Graphics/Configs/Units/TuningConfig.h`](src/Graphics/Configs/Units/TuningConfig.h)
