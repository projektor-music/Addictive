# ViewportHorizontalConfig

## Related docs
- **Source**: [`src/Graphics/Configs/Components/ViewportHorizontalConfig.h`](../../../../../../src/Graphics/Configs/Components/ViewportHorizontalConfig.h).
- [`../../Components/Viewport/ViewportHorizontalComponent.md`](../../Components/Viewport/ViewportHorizontalComponent.md) — the component this styles, including the vertical-to-horizontal wheel remap and the deliberately-deferred input/behavior hardcodes.
- [`../_module.md`](../_module.md) — the key/`ConfigFactory` architecture this config is one instance of.

## Role
Carries only the shared per-axis fixed-size fields for `ViewportHorizontalComponent`.

## Design reasoning

No colour or layout fields exist because a viewport has no visible chrome of its own beyond its scrolled content — there is nothing else for this config to hold today. The one behavior-tuning value that arguably belongs here (`scrollAmount`, currently a hardcoded local constant in the component) is deliberately not yet promoted into this config — see `ViewportHorizontalComponent.md`'s note on deferring input/behavior hardcodes until a unified accessibility pass.

## Reference

Every member of `ViewportHorizontalConfig`, one line each:

- `explicit ViewportHorizontalConfig(std::optional<int> fixedWidth = std::nullopt, std::optional<int> fixedHeight = std::nullopt)` — constructs the value object.
- `getFixedWidth() const` — returns `fixedWidth` (`std::nullopt` means that axis flexes); groundwork, not yet consumed by `resized()`.
- `getFixedHeight() const` — returns `fixedHeight`, same rule.
- `fixedWidth`, `fixedHeight` *(private)* — the only fields (resizes plan §4.2).
