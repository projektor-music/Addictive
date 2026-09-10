# ViewportVerticalConfig

## Related docs
- [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md)
- [`docs/human-documentation/src/Graphics/Components/Viewport/ViewportVerticalComponent.md`](docs/human-documentation/src/Graphics/Components/Viewport/ViewportVerticalComponent.md)
- [`docs/human-documentation/src/Graphics/Configs/Components/ViewportHorizontalConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/ViewportHorizontalConfig.md)
- [`docs/glossary.md#per-axis-fixedness`](docs/glossary.md#per-axis-fixedness)
- [`docs/glossary.md#config`](docs/glossary.md#config)

## Role
Behaviour data for
[`ViewportVerticalComponent`](docs/human-documentation/src/Graphics/Components/Viewport/ViewportVerticalComponent.md):
scroll feel and the per-axis fixed size, plus the two edge keys.

## Design reasoning

**Field-for-field identical to
[`ViewportHorizontalConfig`](docs/human-documentation/src/Graphics/Configs/Components/ViewportHorizontalConfig.md),
deliberately.** Two configs that differ only in the axis they describe should not also differ in how
they are written; a reader who has understood one has understood both, and a field added to one is
obviously missing from the other.

**It carries a scroll amount even though the wheel needs no remapping.** The component overrides no
mouse handling — `juce::Viewport` scrolls vertically from a vertical wheel on its own — so the number
could have been left to JUCE's default single step of 16. It is authored anyway, because a default of
16 is a number this plugin never chose, and because one authored value across both viewport classes is
what makes a wheel gesture feel the same wherever it lands.

**No colour roles.** A viewport paints nothing; whatever it views paints itself.

**`operator==` is defaulted** so a whole config can be compared in one expression. It exists for the
[`ConfigFactory`](docs/human-documentation/src/Graphics/Configs/ConfigFactory.md) round-trip tests:
comparing getter by getter meant naming every field, and a field added later than the assertion was
written went unchecked.

## History & evolution
Created 2026-09-10 alongside its component, and unchanged since. Its shape was not designed
independently — it was copied from `ViewportHorizontalConfig`, which is the decision recorded above
rather than an accident of authoring.

## Open questions / friction with Plugin-vision
None recorded.

## Reference
- `ViewportVerticalConfig(float scrollAmount, std::optional<int> fixedWidth, std::optional<int> fixedHeight, std::optional<ConfigKeys::EdgeType> marginKey, std::optional<ConfigKeys::EdgeType> paddingKey)`
  — the only constructor; every parameter but the first defaults to absent.
- `getScrollAmount()` — pixels travelled per unit of wheel movement.
- `getFixedWidth()` / `getFixedHeight()` — the per-axis fixed size, or absent where that axis flexes.
- `getMarginKey()` / `getPaddingKey()` — which `EdgeConfig` entries the box model resolves.
- `operator==` — defaulted, field by field.
- `scrollAmount`, `fixedWidth`, `fixedHeight`, `marginKey`, `paddingKey` — the five stored fields, one
  per getter above.

## Source files

**Documents this file:**
- [`src/Graphics/Configs/Components/ViewportVerticalConfig.h`](src/Graphics/Configs/Components/ViewportVerticalConfig.h)

**Related — source for files this doc refers to:**
- [`src/Graphics/Configs/Components/ViewportHorizontalConfig.h`](src/Graphics/Configs/Components/ViewportHorizontalConfig.h)
- [`src/Graphics/Components/Viewport/ViewportVerticalComponent.h`](src/Graphics/Components/Viewport/ViewportVerticalComponent.h)
- [`src/Graphics/Configs/ConfigFactory.h`](src/Graphics/Configs/ConfigFactory.h)
- [`src/Graphics/Configs/ConfigKeys.h`](src/Graphics/Configs/ConfigKeys.h)
