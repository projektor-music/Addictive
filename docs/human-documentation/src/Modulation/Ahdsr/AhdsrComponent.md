# AhdsrComponent

## Related docs
- Its own layout config: [`docs/human-documentation/src/Modulation/Ahdsr/AhdsrConfig.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrConfig.md).
- Its largest child: [`docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphComponent.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphComponent.md).
- The two controls each stage column pairs: [`docs/human-documentation/src/Graphics/Components/InteractiveSlider/KnobComponent.md`](docs/human-documentation/src/Graphics/Components/InteractiveSlider/KnobComponent.md) and [`docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md).
- The base it extends, whose call-order rule it has to obey: [`docs/human-documentation/src/Graphics/Components/General/PanelComponent.md`](docs/human-documentation/src/Graphics/Components/General/PanelComponent.md).
- The closest existing precedent for a Unit composing parameter-bound labels: [`docs/human-documentation/src/Graphics/Units/TuningComponent.md`](docs/human-documentation/src/Graphics/Units/TuningComponent.md).
- [`docs/glossary.md`](docs/glossary.md) — **anchor AHDSR**, **fit action**, **visible span**, **tension / shape**.
- [`docs/conventions.md`](docs/conventions.md) — the shared-`StateColorType` rule this card's chrome cue depends on, and the parent-resolves-child's-style pattern its placement uses.

## Role
The anchor amplitude envelope's card: the editable graph across the top, five stage columns beneath it, inside a panel shell with an "AHDSR" header.

## Design reasoning

**Each stage gets a knob *and* a draggable number, not one control** (settled 2026-08-23). The readout already owns number formatting, drag-to-adjust, double-click reset and parameter listening, so pairing reuses all of it instead of reimplementing formatting inside the knob. It also leaves two ways to set a value — drag the knob for feel, drag the number for precision. The accepted cost is two components per parameter that must agree on the same `juce::RangedAudioParameter`, which is why both are constructed from the same `apvts.getParameter()` result in one place rather than each looking it up.

**Two draggable-label keys, because sustain is not a time.** The four times read in milliseconds and sustain reads in decibels, and the two differ in decimal places and drag sensitivity — both per-key properties. `ConfigKeys.h`'s rule 4 covers exactly this: an underscore marks a key for one specific parameter, hence `AhdsrTextLabelDraggable_Sustain`.

**The card draws in the modulator panel's own chrome colours, and that is a protection cue rather than a style preference.** This envelope is fixed in place — it cannot be deleted or reordered the way a modulator card can — so it has to read as part of the panel's frame rather than as one more card sitting inside it. Its `PanelConfig` and `HeaderConfig` **share** `ModulationPanel_*` and `ModulationHeader_*` outright instead of declaring their own keys that happen to hold the same colours.

That is the one case `ConfigKeys.h`'s rule 7 permits sharing for: owners permanently co-located by design and never expected to diverge. And the sharing is load-bearing rather than tidy — separate keys holding matching colours would break the cue **silently** the first time the panel's chrome was re-skinned, which is precisely the failure the rule exists to prevent. The header also carries no close and no minimize button, for the same reason: there is nothing here to close.

**Graph on top, knob row beneath** (developer's decision, 2026-08-23). The card's first draft put the graph on the left with the five knob columns in a row beside it, and it was rejected because a horizontal knob row competing for the same width starves the graph — and the graph is what the whole card exists for. Stacking gives the graph the card's full width. The named fallback, if the arrangement does not survive the approval gate, is graph-left with the five knobs stacked vertically in a single column on the right; it was deliberately **not** built up front, because rewriting is cheap and building both speculatively is wasted work.

**Every split goes through `layoutRow()`, even the single-child ones.** That call is the one point at which the editor-wide downscale step is applied, so a component that positions a child with `setBounds()` silently opts that child out of `GlobalScaleManager` — with nothing to report it. Laying out one child through a one-element vector looks redundant and is not.

**The knob row is laid out as a *column*, purely to get the knob centred horizontally.** `layoutRow()` aligns a fixed-size child on the **cross** axis only, so a row would centre the knob vertically and leave it pinned to the left of its slot — five knobs all hugging one side of their columns. In a column the cross axis is the horizontal one, which is the axis that needs centring. This is a non-obvious use of the helper and the reason is written at the call site.

**The two text rows are sized in pixels while the graph/row split is a ratio.** Type does not scale with a ratio — a name label given a proportional height stops matching its own font — but a dial does. So the card's vertical division is a ratio and the label heights are pixel constants.

**It overrides `getFixedWidth()`/`getFixedHeight()` rather than inheriting `PanelComponent`'s forwarding.** The base forwards its `PanelConfig`'s pair; this class forwards its own `AhdsrConfig`'s. Reading a size from two configs would let them disagree, and the card's size is a property of the card.

**Placement resolves the panel's header height from the factory rather than calling `getContentTop()`.** `PanelComponent` hides any child sitting above its content top as "inside the header", silently — so the editor has to know that line. `getContentTop()` is `protected`, and the panel holds only its header's *key*, so the editor resolves the `HeaderConfig` through `ConfigFactory` the same way the panel does internally. That is the established parent-needs-child's-style-as-layout-input route rather than a workaround, and `hasHeader()` has to be checked first because `getHeaderKey()` dereferences an optional.

**It is placed directly into `modulatorPanel`, not into the planned two-tier modulator strip.** No compact grab bar, no horizontal scrolling. Building that strip for a single card that cannot be removed or reordered would be designing it against nothing; it arrives when there is a second modulator to justify it.

## History & evolution

**Created 2026-08-23**, as the fifth and final chapter of Phase 1 — the last piece before the interface-approval gate, and the point at which the anchor envelope first appears on screen.

**It fits the modulator panel, which the plan was not sure it would.** The plan estimated the panel at roughly 266 px tall at the 1300×700 reference and flagged height as the constraint that might force the vertical-stack fallback. Computed from the constants it is actually **278** (`700 × (1 − 0.6) − 2`), and the card's 240 px placed below a 20 px header strip plus an 8 px gap ends at 268 — so it fits with 10 px of slack. Tight, but the fallback was not needed.

## Open questions / friction with Plugin-vision

- **The value readouts show no units.** They print `80.0` and `-12.0` where the plan's own sketch shows `80 ms` and `-12 dB`. `TextLabelDraggableConfig` has a decimal-places field but no unit suffix, so adding one would touch a shared config and every widget using it. Left alone deliberately: the tuning fields have the same shape today, where the *name label* carries the meaning. It reads acceptably for `Attack 80.0` and genuinely ambiguously for `Sustain −12.0`, which makes it a gate question rather than a settled decision.
- **The knob and the readout are two controls on one value, with no shared drag state.** Dragging one while the other is mid-gesture is not prevented. In practice a mouse can only be in one place, but nothing enforces it.
- **Every pixel value is a first draft for the gate** — the 420×240 card, the 0.62 graph share, the 14/18 px label rows, the 12/8 px placement offsets.
- **`Constants::ahdsrCardOffsetX`/`OffsetY` are placeholders.** They position one card by hand; the two-tier strip will eventually own where cards sit, at which point they stop being positions and become the strip's own padding.

## Reference

- `AhdsrComponent(ConfigKeys::AhdsrType, ParameterRegistry&)` — resolves the config (twice: once for the base's panel key, once for its own), builds the graph and all five stage columns, then calls `applyFixedSizeFromConfig()`.
- `~AhdsrComponent()` — defaulted; every child is a `unique_ptr`.
- `void resized() override` — splits content into graph and stage row, lays out five columns, chains to `PanelComponent::resized()` **last**.
- `std::optional<int> getFixedWidth() / getFixedHeight() const override` — forwards `AhdsrConfig`'s pair, overriding the base's forwarding of `PanelConfig`'s.
- `enum Stage { Attack, Hold, Decay, Sustain, Release, StageCount }` *(private)* — left-to-right column order, which is also time order.
- `struct StageColumn` *(private)* — one stage's knob, name and value readout, kept adjacent because they are only ever built, laid out and destroyed together.
- `const AhdsrConfig& config` *(private)*, `std::unique_ptr<AhdsrGraphComponent> graph` *(private)*, `std::array<StageColumn, StageCount> columns` *(private)*.
- `JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR`.

## Source files

**Documents this file:**
- [`src/Modulation/Ahdsr/AhdsrComponent.h`](src/Modulation/Ahdsr/AhdsrComponent.h)
- [`src/Modulation/Ahdsr/AhdsrComponent.cpp`](src/Modulation/Ahdsr/AhdsrComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Modulation/Ahdsr/AhdsrConfig.h`](src/Modulation/Ahdsr/AhdsrConfig.h)
- [`src/Modulation/Ahdsr/AhdsrGraphComponent.h`](src/Modulation/Ahdsr/AhdsrGraphComponent.h)
- [`src/Graphics/Components/General/PanelComponent.h`](src/Graphics/Components/General/PanelComponent.h)
- [`src/Graphics/Components/General/TextLabelStaticComponent.h`](src/Graphics/Components/General/TextLabelStaticComponent.h)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.h`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.h)
- [`src/Graphics/Components/InteractiveSlider/KnobComponent.h`](src/Graphics/Components/InteractiveSlider/KnobComponent.h)
- [`src/PluginEditor.h`](src/PluginEditor.h)
- [`src/PluginEditor.cpp`](src/PluginEditor.cpp)
- [`src/Core/Util/Constants.h`](src/Core/Util/Constants.h)
