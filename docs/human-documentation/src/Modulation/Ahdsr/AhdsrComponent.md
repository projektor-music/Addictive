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
The anchor amplitude envelope's card: the editable graph across the top, a time-axis scrollbar under it, five stage columns beneath that, inside a headerless panel shell docked at the left of the modulator dock.

## Design reasoning

**Each stage gets a knob *and* a draggable number, not one control** (settled 2026-08-23). The readout already owns number formatting, drag-to-adjust, double-click reset and parameter listening, so pairing reuses all of it instead of reimplementing formatting inside the knob. It also leaves two ways to set a value — drag the knob for feel, drag the number for precision. The accepted cost is two components per parameter that must agree on the same `juce::RangedAudioParameter`, which is why both are constructed from the same `apvts.getParameter()` result in one place rather than each looking it up.

**Two draggable-label keys, because sustain is not a time.** The four times read in milliseconds and sustain reads in decibels — but what the two *keys* differ in is drag sensitivity alone, not decimal places; see [`docs/human-documentation/src/Modulation/Ahdsr/AhdsrConfig.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrConfig.md) for the correction. `ConfigKeys.h`'s rule 4 covers exactly this: an underscore marks a key for one specific parameter, hence `AhdsrTextLabelDraggable_Sustain`.

**The readouts print their unit as of 2026-08-24** — `80.00 ms` and `-12.00 dB` where they read `80.0` and `-12.0`. The card is where the ambiguity was worst, since `Sustain -12.0` gave a reader nothing to go on, and it is the entry `docs/deferred.md` carried until this closed it. The card does not format anything itself: each label asks its parameter, which owns its own unit and precision (see [`docs/human-documentation/src/Core/Parameters/ParameterFormats.md`](docs/human-documentation/src/Core/Parameters/ParameterFormats.md)). **Worth knowing before widening anything:** `16000.00 ms` is the widest string the card can produce and it very nearly touches both edges of its field, which the `Ahdsr_WidestValues` screenshot baseline exists to hold.

**The card draws in the modulator panel's own chrome colours, and that is a protection cue rather than a style preference.** This envelope is fixed in place — it cannot be deleted or reordered the way a modulator card can — so it has to read as part of the dock's frame rather than as one more card sitting inside it. Its `PanelConfig` **shares** `ModulationPanel_*` outright instead of declaring its own keys that happen to hold the same colours.

That is the one case `ConfigKeys.h`'s rule 7 permits sharing for: owners permanently co-located by design and never expected to diverge. And the sharing is load-bearing rather than tidy — separate keys holding matching colours would break the cue **silently** the first time the panel's chrome was re-skinned, which is precisely the failure the rule exists to prevent.

**It has no header, and that is the same argument taken one step further** (settled 2026-08-23, after the approval gate). Every *other* modulator card will carry a title strip; this one is the only **global** modulator — fixed in place, always in the same spot, and impossible to close, remove or reorder — so a title labels something that cannot be confused with anything else. Removing it leaves the protection cue carried by the panel body alone, which is if anything a stronger version of the same idea: the card is now literally a coloured region of the dock rather than a titled object inside it.

The 20 px the header used to occupy went **back to the graph and the knob row**, not into a shorter card: the developer explicitly liked the card's 240 px height, so the card kept it. No code change was needed for that — `AhdsrComponent::resized()` already starts from `getContentTop()`, which a headerless `PanelConfig` makes 0, so the content simply expands into the freed space. The `AhdsrHeader` `HeaderType` key and its `ConfigFactory` entry were deleted rather than left unused.

**Graph on top, knob row beneath** (developer's decision, 2026-08-23). The card's first draft put the graph on the left with the five knob columns in a row beside it, and it was rejected because a horizontal knob row competing for the same width starves the graph — and the graph is what the whole card exists for. Stacking gives the graph the card's full width. The named fallback, if the arrangement does not survive the approval gate, is graph-left with the five knobs stacked vertically in a single column on the right; it was deliberately **not** built up front, because rewriting is cheap and building both speculatively is wasted work.

**The scrollbar's strip comes out of the knob row's share, not the graph's, and that is what made it free** (2026-08-23). The developer spotted that the band between the graph's frame and the knobs looked like exactly enough room for a scrollbar. Measured, it was **4 px** — enough to draw a bar in, and nowhere near enough to grab one in. A taller component placed there would have overlapped the knobs and stolen presses from their top edge, which is not a trade worth making for a scrollbar.

What made it work is that the knob is a **fixed 44 px in a 58 px slot**. Taking the 10 px strip from the column area rather than from the graph spends slack that was doing nothing: the graph keeps its full plotting height, the knobs move down about 10 px, and 10 + 48 + 14 + 18 comes to exactly the 90 px below the graph. The rejected alternative was lowering `graphHeightRatio`, which would have cost the graph real height to solve a problem the knob row was already able to pay for.

**The card owns the wiring, because neither of the two components should own the other.** The graph holds the view state and the bar draws it, so `AhdsrComponent` runs two one-directional wires: `graph->onViewChanged` pushes into `scrollBar->setView()`, and `scrollBar->onViewStartChanged` pushes into `graph->setViewStart()`. Neither call fires the other's callback, which is what stops the pair chasing each other — see [`ScrollBarHorizontalComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/ScrollBarHorizontalComponent.md) for why silence was chosen over a re-entrancy guard.

**Every split goes through `layoutRow()`, even the single-child ones.** That call is the one point at which the editor-wide downscale step is applied, so a component that positions a child with `setBounds()` silently opts that child out of `GlobalScaleManager` — with nothing to report it. Laying out one child through a one-element vector looks redundant and is not.

**The knob row is laid out as a *column*, purely to get the knob centred horizontally.** `layoutRow()` aligns a fixed-size child on the **cross** axis only, so a row would centre the knob vertically and leave it pinned to the left of its slot — five knobs all hugging one side of their columns. In a column the cross axis is the horizontal one, which is the axis that needs centring. This is a non-obvious use of the helper and the reason is written at the call site.

**The two text rows are sized in pixels while the graph/row split is a ratio.** Type does not scale with a ratio — a name label given a proportional height stops matching its own font — but a dial does. So the card's vertical division is a ratio and the label heights are pixel constants.

**It overrides `getFixedWidth()`/`getFixedHeight()` rather than inheriting `PanelComponent`'s forwarding.** The base forwards its `PanelConfig`'s pair; this class forwards its own `AhdsrConfig`'s. Reading a size from two configs would let them disagree, and the card's size is a property of the card.

**Placement resolves the *dock's* header height from the factory rather than calling `getContentTop()`.** `PanelComponent` hides any child sitting above its content top as "inside the header", silently — so the editor has to know that line for the panel it is placing into. `getContentTop()` is `protected`, and the panel holds only its header's *key*, so the editor resolves the `HeaderConfig` through `ConfigFactory` the same way the panel does internally. That is the established parent-needs-child's-style-as-layout-input route rather than a workaround, and `hasHeader()` has to be checked first because `getHeaderKey()` dereferences an optional. (This concerns `ModulationPanel`'s header, which still exists — not the card's own, which no longer does.)

**It is docked at the left of `modulatorPanel`, not placed into the planned two-tier modulator strip.** No compact grab bar, no horizontal scrolling. Building that strip for a single card that cannot be removed or reordered would be designing it against nothing; it arrives when there is a second modulator to justify it. Since 2026-08-23 the dock reserves an assignment strip above the card and a `ModulatorRackPanel` to its right, so the zones the strip will eventually own are at least marked out.

## History & evolution

**Created 2026-08-23**, as the fifth and final chapter of Phase 1 — the last piece before the interface-approval gate, and the point at which the anchor envelope first appears on screen.

**~~It fits the modulator panel with 10 px of slack.~~ It did not, and the arithmetic that said so was wrong** (corrected 2026-08-23). The original claim here computed the panel's height as `700 × (1 − 0.6) − 2 = 278`. But `PluginEditor::resized()` multiplied `bounds.getHeight()` — the editor height *after* the 28 px tab row and a 1 px trim, so **671**, not 700. The panel was really **266** px, and the card's 20 px header + 8 px gap + 240 px body came to 268: the card's bottom two pixels were being clipped the whole time, by a parent that clips silently.

Nothing could have caught it. Every screenshot entry renders one component in isolation, so a card overflowing its parent is invisible to the harness, and the same `resized()` also had the panels overlapping by 26 px with a 30 px dead strip below them. It was found by hand-checking the arithmetic before the dock rework, not by anything failing.

**The dock now has room by construction, and a test that says so.** `Constants::modulatorPanelHeight` is 300; the stack inside it is 20 (dock header) + 28 (assignment strip) + 8 (gap) + 240 (card) = 296. `ModulatorDockLayoutTests` asserts that stack against the constant, so a future change to any one of the four fails a test instead of clipping a card.

## Open questions / friction with Plugin-vision

- **The value readouts show no units.** They print `80.0` and `-12.0` where the plan's own sketch shows `80 ms` and `-12 dB`. `TextLabelDraggableConfig` has a decimal-places field but no unit suffix, so adding one would touch a shared config and every widget using it. Left alone deliberately: the tuning fields have the same shape today, where the *name label* carries the meaning. It reads acceptably for `Attack 80.0` and genuinely ambiguously for `Sustain −12.0`, which makes it a gate question rather than a settled decision.
- **The knob and the readout are two controls on one value, with no shared drag state.** Dragging one while the other is mid-gesture is not prevented. In practice a mouse can only be in one place, but nothing enforces it.
- **Most pixel values are still first drafts** — the 420×240 card, the 0.62 graph share, the 14/18 px label rows, the 12/8 px placement offsets. The card's 240 px height is the one the developer has explicitly confirmed and asked to keep.
- **The graph and knob row silently absorbed the header's 20 px**, since the split is a ratio of whatever height is left. That is the intended outcome, but it means the 0.62 graph share now divides a taller box than it was authored against — worth re-judging by eye rather than assuming it still balances.
- **`AhdsrConfig`'s own `paddingKey` is never read**, found 2026-08-23. It names `AhdsrCard_Padding` (6 px on all four edges), but `AhdsrComponent` does not override `getPaddingKey()`, so `PanelComponent`'s forwarding wins and the card actually uses `AhdsrPanel`'s `Panel_Padding` — 3 px on top, **zero on the other three sides**. That is why the graph runs edge-to-edge across the card rather than sitting inside a 6 px band. Not fixed here, because honouring the intended padding would move every child and is a look change rather than a bug fix; it needs a decision, not a patch.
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

## Keyboard navigation (2026-10-04)

- A navigation level: a bordered section the keyboard steps into with Page Down, its groups flattened into it.
- The level carries a Title Case title, which a screen reader announces as the group's name.

The card wires the scrollbar's zoom handles to the graph's `setViewRange()` as a third one-directional wire, added 2026-10-31.

- 2026-11-09: the developer removed the editor-wide downscale because shrunk controls were too small to use and the ladder cost more than a smaller window is worth, so 1300×720 is now the default and minimum size; rejected: keeping the 0.5–1.0 ladder.
