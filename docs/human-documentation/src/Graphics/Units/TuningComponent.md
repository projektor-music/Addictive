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

**`descriptorRatio` went from 0.6 to 0.5 on 2026-08-24, and the reason is a good example of a constant outliving its premise.** Its own comment justified the descriptor taking the wider share with "the field beside it only ever holds a few digits". That stopped being true the day the fields began printing their parameter's unit: `-100 ct` no longer fit the cent field, and `juce::Graphics::drawText` **clips with an ellipsis rather than shrinking**, so the cent field silently lost its unit at its widest value. The even split reclaims the room from the descriptor, which had slack — `Semitone` is the longest of the three and still clears its narrower box. **Two alternatives were rejected by the developer:** shrinking the tuning fields' `textHeight` from 18 to 15 (the value would stop reading as the emphasised half of each descriptor/field pair), and widening `TuningComponent` from 200 to 220 (the panel is a fixed-width member of `OvertoneComponent`'s row, so the harmonic editor would have paid for it). **Nothing would have caught this without a test posing the extremes** — the fields flex, so there is no fixed width to inspect, and the default `0 ct` fits comfortably; the `TuningComponent_WidestValues` screenshot baseline exists for exactly this and found it immediately.

**Refined 2026-08-07 into a sharper line: a *ratio* is structure and stays local; a *distance* is spacing and moved to the box model.** Converting this unit split the old constant set in two. `gap` — one number serving as outer inset, row spacing and inter-column spacing at once — is **gone**, replaced by [`EdgeConfig`](docs/human-documentation/src/Graphics/Configs/Shared/EdgeConfig.md) keys: `TuningComponent_Padding` on the unit, and a margin on each child. `middleRatio`, `descriptorRatio` and `fieldRatio` stayed, because they describe how the unit *divides itself*, which no amount of spacing config can express. The developer's call, and the reason it is worth stating: the old boundary ("internal layout stays internal") was too coarse to answer where a margin belongs.

**`resized()` now contains no spacing arithmetic at all.** Children tile their column exactly; every gap between them is two adjacent margins meeting, and every outer inset is the unit's padding plus one child margin. That was the developer's stated acceptance test for the whole box-model design, and this is the second component to meet it.

**The right column's descriptor/field pairs split unevenly, and that is a deliberate response to the `textHeight` clamp.** `fieldRatio` gives the draggable value the larger share of each pair. With `textHeight` now a maximum capped by the content box, an even split left the value's font capped far below its authored 18 — four elements stacked in a 60px unit leave every box short. **Rejected alternative: raising the unit's `fixedHeight`.** The developer's ruling was explicit — *"do increase height of the draggable components within the 60 pixels"* — so the room comes out of the descriptors, which are secondary information, rather than out of the unit's footprint, which other layout depends on.

**Retuned 2026-08-07 to `0.52`, and this is where the box model paid off twice over.** The first pass at `0.6` fixed the value fields but left the right column's descriptors at an 8px font — legible only barely, and visibly smaller than the left column's. The developer's fix asked for +4px on those descriptors, sourced half from the fields and half from the margins, with the fields keeping the size they already had. Both halves were reachable without touching a single hardcoded number:

- `fieldRatio` `0.6 → 0.52` moves 2px of *bounds* from each field to the descriptor above it (a 29px pair becomes a 14px descriptor over a 15px field, where it was 12/17).
- Both children's vertical margin drops `2 → 1`, returning 2px of *content* height to everything in the unit.

Together the descriptor gains 4px of content (8 → 12), while the field's visible box is left **exactly the size it already was** — its bounds lost 2px and its margin handed 2px back. The drag box simply sits 1px lower. Getting a "make this bigger without making that smaller" change to come out as two constants is the argument for the whole system.

**The margin is deliberately asymmetric — horizontal 2, vertical 1 — and the asymmetry is load-bearing.** Vertical pixels are the scarce resource here (four stacked elements in 60px) and horizontal ones are not. Because `textHeight` is capped by the content box, every vertical margin pixel comes straight out of a font size, while a horizontal one merely narrows a box with room to spare. See [`EdgeConfig`](docs/human-documentation/src/Graphics/Configs/Shared/EdgeConfig.md) — this is the first place its per-edge design earned its keep, rather than a uniform single value doing.

**Known consequence, accepted:** the right column's descriptors still render at a smaller font than the left column's, since three rows and four elements cannot both fit the same 58px at the same size. This is structural, not a bug to chase.

**Second known consequence, from the vertical margin drop:** the left column also tightened — its row gaps went 4px → 2px, its outer top/bottom inset 3px → 2px, and its value fields' font rose 15 → 17 (nearer the authored 18). That column did not need the change; it inherits it because both columns share one margin key per child type. Splitting them per column would buy independence at the cost of two more keys, and was judged not worth it while the shared result looks right.

**A second consequence: the visible separation between the columns grew.** `middleGap` is now additional separation *on top of* ordinary widget spacing, because the two innermost children each contribute a margin as well. The authored 10 renders as 14.

**Derives [`BaseComponent`](docs/human-documentation/src/Graphics/Components/BaseComponent.md) directly (2026-07-09, resizes plan Chapter 1) — there is deliberately no `BaseUnit` intermediate.** The migration gives the unit the shared `isResizable()`/fixed-size contract so it can participate in `layoutRow()`-managed rows: the old `static constexpr defaultWidth/defaultHeight` host hints moved into `TuningConfig` as `fixedWidth`/`fixedHeight` (absolute pixel constants authored against the 1300×700 reference), the two `getFixedWidth()`/`getFixedHeight()` overrides forward to the config (`isResizable()` itself is derived from these, non-virtual, since resizes plan §4.2), and the constructor ends with `applyFixedSizeFromConfig()` so the fixed size is established before any parent's `layoutRow()` first reads it. Deliberately says nothing about how the unit composes its own children — the `Units/` composition-vs-inheritance question stays open (see the resizes plan's Known Issues).

## History & evolution

**`TuningComponent` is the first composite, and it created the `Units/` folder by existing** (see [`docs/human-documentation/src/Graphics/Units/_module.md`](docs/human-documentation/src/Graphics/Units/_module.md)'s History — the primitive/composite split emerged the moment this component did).

**Redesigned from proportional to stacked, key-based layout (`a7d2200`, 2026-07-01).** The original (`00dbac6`, 2026-06-27) laid out five `DraggableTextLabel` children with *proportional widths*. The redesign (a) introduced `TextLabelStaticComponent`/[`TextLabelStaticConfig`](docs/human-documentation/src/Graphics/Configs/Components/TextLabelStaticConfig.md) as a **new widget specifically for the field descriptors** — the first consumer to force "a label that is only a label" out of the draggable one (the `TextLabel` → `TextLabelStatic`/`TextLabelDraggable` split), (b) moved to a stacked layout, and (c) converted to key-based construction (`ConfigKeys::TuningType`).

**Fixed sizes migrated out of the component into the config (`a21a62e`/`e1ec39f`, 2026-07-09).** `TuningComponent::defaultWidth`/`defaultHeight` (200/60) were deleted and became `TuningConfig` `fixedWidth`/`fixedHeight` — absolute pixel constants authored against the 1300×700 reference resolution. The direction of travel is the point: the component stops being the source of truth for its own size, and the config becomes it. This paired with the `BaseComponent` migration (Design reasoning above; `e1f7a47`/`d21e90c`, same day, verified visually inert at 24/24 screenshots 0.00% diff), which gave the unit the shared `isResizable()`/fixed-size contract and made `applyFixedSizeFromConfig()` the constructor's last step.

**It drew an outline around a box it never filled, until 2026-08-08 (Chapter 6.2(b)).** `paint()` stroked
a rectangle and stopped, and `TuningConfig` had no background field to draw from — so the unit's interior
was whatever happened to be behind it. That went unnoticed because
[`TuningPanelComponent`](docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md), its wrapper, is
deliberately transparent, so the visible fill came from the oscillator panel two levels up. The unit now
paints its own surface and no longer depends on an ancestor to look finished.

**Filled before the outline, both on `getBorderBounds()`.** Drawing the fill second would paint over the
inner half of the stroke; using `getLocalBounds()` — or `fillAll()`, which the plan originally specified —
would flood the margin band the box model reserves.

### The pitch stack's label band moves here, as a public pure static (2026-09-11)

**`MusicalScaleComponent` authored 48px for its descriptor column while this unit computed 56 from its own ratios, so the two stacked units were 8px apart at every width but the one they were measured at.** They could only ever have agreed by coincidence, and nothing reported it because each unit's own layout suite was correct about itself.

**The arithmetic became `labelBandWidth()`, a public pure static the scale unit reads.** *Rejected:* re-tuning the scale unit's 48 to 56, which agrees at one width and drifts again the moment either unit's padding changes. *Rejected:* one shared constant in `ConfigFactory`, which makes the two agree on a number rather than on a derivation, and cannot be swept across widths the way a pure function can.

**The direction of the dependency is forced rather than chosen.** This unit's split is the constrained one — its value field has to fit `"-100 ct"` and its descriptor has to fit `"Semitone"`, where the scale unit's descriptors are short words with room to spare — so 56 is already near its floor and moving it down to 48 would have risked clipping.

**`middleRatio`, `middleGap` and `descriptorRatio` became class constants** so `labelBandWidth()` can reach them; they stay out of config because a ratio says how this unit *divides*, which is structure, where the box model owns how far things sit apart.

## Reference

Every member of `TuningComponent`, one line each:

- `TuningComponent(ConfigKeys::TuningType key, ParameterRegistry& registry)` — mandatory registry reference; resolves the octave/semitone/cent/coarsePitch/frequencyOffset parameters and builds all ten child components; ends with `applyFixedSizeFromConfig()` (must come after the children exist — `setSize()` fires `resized()` immediately).
- `void paint(juce::Graphics&) override` — fills `getBorderBounds()` with `config.getBackgroundKey()`, then strokes the same rectangle with `config.getOutlineKey()`. Fill first, so the stroke sits on top of its own edge. These are the two visual elements this Unit draws itself, beyond composing children; the fill was added 2026-08-08.
- `void resized() override` — takes `getContentBounds()` (inside the unit's padding), splits it into two columns via `middleRatio` and `middleGap`, delegates to `layoutLeftColumn()`/`layoutRightColumn()`. No spacing arithmetic.
- `getFixedWidth()` / `getFixedHeight()` `const override` — the `BaseComponent` contract (`std::optional<int>` since resizes plan §4.2), each a one-line forward to the matching `TuningConfig` field (these replaced the old `static constexpr defaultWidth/defaultHeight` host hints, 2026-07-09). No `isResizable()` override any more — `BaseComponent::isResizable()` is non-virtual, derived from these two.
- `const TuningConfig& config` *(private)* — resolved style/key data.
- `ParameterRegistry& registry` *(private)* — mandatory, immediately consumed (contrast with `PresetBrowserComponent`'s unused optional pointer).
- `std::unique_ptr<TextLabelDraggableComponent> octave`, `semitone`, `cent`, `coarsePitch`, `frequencyOffset` *(private)* — the five bound-parameter fields.
- `std::unique_ptr<TextLabelStaticComponent> octaveLabel`, `semitoneLabel`, `centLabel`, `coarsePitchLabel`, `frequencyOffsetLabel` *(private)* — the five descriptor labels.
- `void layoutLeftColumn(juce::Rectangle<int> bounds)` *(private)* — lays out octave/semitone/cent with each descriptor beside its field; three rows tiling `bounds`, split horizontally by `descriptorRatio` — **an even 0.5 since 2026-08-24**, where it was 0.6 in the descriptor's favour. Renamed from `drawLeftComponent` on 2026-08-07 — its own doc comment already noted it drew nothing, and its signature changed anyway.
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
