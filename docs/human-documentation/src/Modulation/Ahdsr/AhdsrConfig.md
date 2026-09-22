# AhdsrConfig

## Related docs
- The component it configures: [`docs/human-documentation/src/Modulation/Ahdsr/AhdsrComponent.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrComponent.md).
- The sibling config for its largest child: [`docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphConfig.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphConfig.md).
- The config whose child-key-holding shape it copies: [`docs/human-documentation/src/Generate/Overtone/OvertoneConfig.md`](docs/human-documentation/src/Generate/Overtone/OvertoneConfig.md).
- The config pattern itself (key + `ConfigFactory`): [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md).
- [`docs/conventions.md`](docs/conventions.md) — the `ConfigKeys` naming rules, including rule 4 on per-parameter keys.

## Role
Layout data for the anchor envelope card: its panel key, its five children's keys, and the proportions and text-row heights its `resized()` divides by.

## Design reasoning

**It holds its children's *keys*, not their configs**, which is the whole reason this file can exist without including `ConfigFactory` — and therefore without the circular dependency that would otherwise follow, since `ConfigFactory` includes every config. That is the same mechanism every parent config in the codebase uses.

**It carries the panel key as one of those children**, following [`OvertoneConfig`](docs/human-documentation/src/Generate/Overtone/OvertoneConfig.md)'s precedent, so the card takes **one** key at construction rather than two. The cost is that its component resolves the config twice — once in the base's initialiser to get the panel key, once for its own member — which is two map lookups at construction and buys a much simpler call site.

**It has no colours of its own, and that is deliberate rather than an omission.** The card's shell colours live on its `PanelConfig`, and every child resolves its own key. A colour field here would be a second place holding the same answer.

**Two draggable-label keys rather than one, and since 2026-08-24 the difference is drag sensitivity alone.** A time spans 0.1 to 16000 ms against sustain's 60 dB, so the same drag has to travel further on a time for the two to feel alike under the hand — a per-key property of [`TextLabelDraggableConfig`](docs/human-documentation/src/Graphics/Configs/Components/TextLabelDraggableConfig.md). It is **not** decimal places: this doc and `structure.md` both said it was until the day `decimalPlaces` left that config for the parameter, at which point the claim was checked and found to have been wrong all along — both keys had specified 1 decimal place the whole time. This is `ConfigKeys.h` rule 4 applied — an underscore marks a key for one specific parameter, hence `AhdsrTextLabelDraggable_Sustain`.

**Proportions are a ratio; text-row heights are pixels.** `graphHeightRatio` says how the card *divides*, so it survives the card being given a different size. `stageNameHeight` and `stageValueHeight` are pixel counts because type does not scale with a ratio — a label given a proportional height stops matching its own font. The general split the codebase already follows: this file says how the card divides, and the box-model edge keys say how far things sit apart.

**`scrollBarKey` and `scrollBarHeight` were added 2026-08-23**, for the time-axis scrollbar between the graph and the knob row. `scrollBarHeight` (10) is a pixel count rather than a ratio, unlike `graphHeightRatio` — the bar's grab band is a fixed physical target, so scaling it with the card would make it harder to hit on a small card, which is exactly backwards. It is also **taller than the bar drawn inside it**; that gap is the grab area and belongs to the bar's own config, not here.

**The card is 209 tall, not 214 (2026-09-22).** The dock's stack was counted from the header strip's
height, which leaves out the panel's own 3px of top padding, so a 214-tall card overhung the 270px
dock by exactly that much and JUCE clipped the difference without reporting it. At 209 the stack of
content top, assign bar, card and bottom gap is `Constants::modulatorPanelHeight` exactly.

## History & evolution

**Created 2026-08-23**, alongside `AhdsrComponent`, as the twentieth `ConfigFactory` family and the last one added in Phase 1 of the anchor-envelope work.

**Its one authored entry, `Ahdsr`, is a first draft in every number**: a 420×240 card, 0.62 of the content height to the graph, 14 px stage names, 18 px value readouts, a 6 px card padding. All of it exists to be reacted to at the interface-approval gate rather than defended.

**2026-09-06 — the card lost 26 px, because the dock did.** Its registered height went from 240 to
214 when `Constants::modulatorPanelHeight` went from 300 to 270. Not a styling decision: the dock's
stack of 20 header strip + 28 assign bar + 8 card offset + card summed to 296 of the old 300, so
shortening the dock without shortening the card here would have clipped the card's bottom 26 px away
with nothing to report it -- JUCE clips children to their parent silently. `AhdsrPanel`'s registered
`PanelConfig` moved in the same commit, or the panel and the card would disagree about one object's
size. The graph absorbs most of the loss at the 0.62 ratio; the card's internal ratios were not
retuned.

## Open questions / friction with Plugin-vision

- **`fixedWidth`/`fixedHeight` are set, so the card does not flex.** That is right while it is placed by hand into `modulatorPanel`, and wrong once the two-tier modulator strip owns card sizing — at which point these two probably become `std::nullopt` and the strip decides.
- **Nothing here can express a unit suffix for the value readouts**, because `TextLabelDraggableConfig` has no such field. See the component's doc: `Sustain −12.0` is genuinely ambiguous without one.

## Reference

Constructor parameters, in declaration order: `panelKey`, `graphKey`, `knobKey`, `timeFieldKey`, `sustainFieldKey`, `descriptorKey`, `graphHeightRatio`, `stageNameHeight`, `stageValueHeight`, `fixedWidth`, `fixedHeight`, `paddingKey`. Each has a `get…()` accessor of the matching name, plus:

- `bool operator==(const AhdsrConfig&) const = default` — field-by-field equality, so the round-trip test can compare a whole object rather than naming fields one at a time.

## Source files

**Documents this file:**
- [`src/Modulation/Ahdsr/AhdsrConfig.h`](src/Modulation/Ahdsr/AhdsrConfig.h)

**Related — source for files this doc refers to:**
- [`src/Modulation/Ahdsr/AhdsrComponent.h`](src/Modulation/Ahdsr/AhdsrComponent.h)
- [`src/Generate/Overtone/OvertoneConfig.h`](src/Generate/Overtone/OvertoneConfig.h)
- [`src/Graphics/Configs/Components/TextLabelDraggableConfig.h`](src/Graphics/Configs/Components/TextLabelDraggableConfig.h)
- [`src/Graphics/Configs/ConfigKeys.h`](src/Graphics/Configs/ConfigKeys.h)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)
