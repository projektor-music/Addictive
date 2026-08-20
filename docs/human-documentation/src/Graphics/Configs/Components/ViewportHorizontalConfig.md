# ViewportHorizontalConfig

## Related docs
- [`docs/human-documentation/src/Graphics/Components/Viewport/ViewportHorizontalComponent.md`](docs/human-documentation/src/Graphics/Components/Viewport/ViewportHorizontalComponent.md) — the component this styles, including the vertical-to-horizontal wheel remap and the deliberately-deferred input/behavior hardcodes.
- [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md) — the key/`ConfigFactory` architecture this config is one instance of.

## Role
Scroll feel and the shared per-axis fixed-size fields for [`ViewportHorizontalComponent`](docs/human-documentation/src/Graphics/Components/Viewport/ViewportHorizontalComponent.md).

## Design reasoning

No colour or layout fields exist because a viewport has no visible chrome of its own beyond its scrolled content. `scrollAmount` — pixels travelled per unit of wheel movement — is the one behaviour value it carries, promoted from a hardcoded local constant in the component on 2026-07-26.

**That promotion reverses an earlier deferral, and the reasoning behind the deferral still stands for everything else it covered.** `scrollAmount` had been deliberately left in the component pending a unified accessibility/input-device pass, on the argument that the several small input hardcodes across `Components/` should be consolidated as one set of behavioural rules rather than fixed one file at a time (see [`ViewportHorizontalComponent.md`](docs/human-documentation/src/Graphics/Components/Viewport/ViewportHorizontalComponent.md) and `Components/_module.md`). What changed is narrower than that argument: the config-extraction sweep's question was only *where the value lives*, and moving it does not decide *what it should be* or how wheel input should behave — which is the part the accessibility pass owns. **The remap logic itself is untouched and still deferred.**

**Gained `marginKey` and `paddingKey` (2026-08-20)**, matching the shape the five `BaseComponent`-family configs already used. Both are `std::nullopt`. **Note the gap this leaves:** `ViewportHorizontalComponent` has no `paint()` and no `resized()` of its own, so authoring either key here would currently do nothing — `juce::Viewport` lays its viewed component out against its own local bounds, which the box model does not reach.

## History & evolution

**Horizontal-only because that's all that was ever needed — directionality as a functional split axis.** The viewport "was initially needed in only one direction, so that is how it was built"; a vertical or 2D viewport isn't a foreseen near-term need (a both-directions case is expected to be rare, "maybe only an effects patcher"). Naming it `ViewportHorizontal` rather than a configurable 2-axis `Viewport` is the same single-functionality granularity principle as `Button` → `ButtonText`/`ButtonIcon` and `BoxSlider` → `BoxSliderHorizontal`/`BoxSliderVertical` — a future `ViewportVertical` would be a sibling component, not a flag on this one (see [`docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md)'s History).

**This config holds only the per-axis fixed-size fields** because a viewport has no visible chrome of its own — the fields arrived with the resizes plan (§4.2) that gave every rendered-element config its `std::optional<int>` `fixedWidth`/`fixedHeight`. The one behavior value that might belong here (`scrollAmount`, a hardcoded local constant in the component) is deliberately deferred until a unified accessibility/input pass, per the config-extraction "deserves it" filter (see [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md)'s History).

## Reference

Every member of `ViewportHorizontalConfig`, one line each:

- `explicit ViewportHorizontalConfig(scrollAmount, fixedWidth = std::nullopt, fixedHeight = std::nullopt)` — constructs the value object.
- `getScrollAmount() const` — returns `scrollAmount`, pixels travelled per unit of wheel movement; `150.0f`.
- `getFixedWidth() const` — returns `fixedWidth` (`std::nullopt` means that axis flexes); groundwork, not yet consumed by `resized()`.
- `getFixedHeight() const` — returns `fixedHeight`, same rule.
- `scrollAmount` *(private)* — `float`; pixels per unit of wheel movement.
- `fixedWidth`, `fixedHeight` *(private)* — the per-axis fixed-size pair (resizes plan §4.2).

## Source files

**Documents this file:**
- [`src/Graphics/Configs/Components/ViewportHorizontalConfig.h`](src/Graphics/Configs/Components/ViewportHorizontalConfig.h)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/Viewport/ViewportHorizontalComponent.h`](src/Graphics/Components/Viewport/ViewportHorizontalComponent.h)
- [`src/Graphics/Components/Viewport/ViewportHorizontalComponent.cpp`](src/Graphics/Components/Viewport/ViewportHorizontalComponent.cpp)
