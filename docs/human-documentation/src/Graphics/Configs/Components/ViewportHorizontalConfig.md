# ViewportHorizontalConfig

## Related docs
- [`docs/human-documentation/src/Graphics/Components/Viewport/ViewportHorizontalComponent.md`](docs/human-documentation/src/Graphics/Components/Viewport/ViewportHorizontalComponent.md) — the component this styles, including the vertical-to-horizontal wheel remap and the deliberately-deferred input/behavior hardcodes.
- [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md) — the key/`ConfigFactory` architecture this config is one instance of.

## Role
Carries only the shared per-axis fixed-size fields for [`ViewportHorizontalComponent`](docs/human-documentation/src/Graphics/Components/Viewport/ViewportHorizontalComponent.md).

## Design reasoning

No colour or layout fields exist because a viewport has no visible chrome of its own beyond its scrolled content — there is nothing else for this config to hold today. The one behavior-tuning value that arguably belongs here (`scrollAmount`, currently a hardcoded local constant in the component) is deliberately not yet promoted into this config — see `ViewportHorizontalComponent.md`'s note on deferring input/behavior hardcodes until a unified accessibility pass.

## History & evolution

**Horizontal-only because that's all that was ever needed — directionality as a functional split axis.** The viewport "was initially needed in only one direction, so that is how it was built"; a vertical or 2D viewport isn't a foreseen near-term need (a both-directions case is expected to be rare, "maybe only an effects patcher"). Naming it `ViewportHorizontal` rather than a configurable 2-axis `Viewport` is the same single-functionality granularity principle as `Button` → `ButtonText`/`ButtonIcon` and `BoxSlider` → `BoxSliderHorizontal`/`BoxSliderVertical` — a future `ViewportVertical` would be a sibling component, not a flag on this one (see [`docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md)'s History).

**This config holds only the per-axis fixed-size fields** because a viewport has no visible chrome of its own — the fields arrived with the resizes plan (§4.2) that gave every rendered-element config its `std::optional<int>` `fixedWidth`/`fixedHeight`. The one behavior value that might belong here (`scrollAmount`, a hardcoded local constant in the component) is deliberately deferred until a unified accessibility/input pass, per the config-extraction "deserves it" filter (see [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md)'s History).

## Reference

Every member of `ViewportHorizontalConfig`, one line each:

- `explicit ViewportHorizontalConfig(std::optional<int> fixedWidth = std::nullopt, std::optional<int> fixedHeight = std::nullopt)` — constructs the value object.
- `getFixedWidth() const` — returns `fixedWidth` (`std::nullopt` means that axis flexes); groundwork, not yet consumed by `resized()`.
- `getFixedHeight() const` — returns `fixedHeight`, same rule.
- `fixedWidth`, `fixedHeight` *(private)* — the only fields (resizes plan §4.2).

## Source files

**Documents this file:**
- [`src/Graphics/Configs/Components/ViewportHorizontalConfig.h`](src/Graphics/Configs/Components/ViewportHorizontalConfig.h)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/Viewport/ViewportHorizontalComponent.h`](src/Graphics/Components/Viewport/ViewportHorizontalComponent.h)
- [`src/Graphics/Components/Viewport/ViewportHorizontalComponent.cpp`](src/Graphics/Components/Viewport/ViewportHorizontalComponent.cpp)
