# HeaderConfig

## Related docs
- **Source**: [`src/Graphics/Configs/Components/HeaderConfig.h`](../../../../../../src/Graphics/Configs/Components/HeaderConfig.h).
- [`../../Components/General/HeaderComponent.md`](../../Components/General/HeaderComponent.md) — the component this styles; height-authority, floating-as-pushed-state, and the outlineMain/outlineAccent role split are covered there and in this file's own doc comment, not repeated here.
- [`../_module.md`](../_module.md) — the key/`ConfigFactory` architecture this config is one instance of.
- [`docs/conventions.md`](../../../../../conventions.md) → "Standardized behavioral config fields" — the general convention this file's central finding motivated.
- [`../../Components/_module.md`](../../Components/_module.md) — the hardcoded-font-height entry, now covering five widgets including this one.

## Role
Visual style data for `HeaderComponent`: optional close/minimize/preset-browser keys, the title string and its colours, and the header's own fixed height.

## Design reasoning

**`textHeight` doesn't drive the title's rendered font size — `getHeaderHeight()` does. This is the concrete example that motivated a new general convention.** `HeaderComponent::paint()` sets the title font via `.withHeight(getHeaderHeight())` (i.e. `config.getHeight()`, the header's own total pixel height), not `config.getTextHeight()`. `textHeight` only affects the `drawText()` bounding rectangle's height, which barely matters visually given top-left justification and no wrapping. **Confirmed as a real gap, not intentional design** — and specifically flagged as something worth doing *correctly and consistently* rather than patched here in isolation: this is now the motivating example for `docs/conventions.md`'s "Standardized behavioral config fields" convention. The fix direction is for a `textHeight`-equivalent field to drive actual font-size scaling identically across every text-rendering config in `Graphics/` — `HeaderConfig`, `ButtonTextConfig`, `ButtonIconConfig`, `MenuDropdownConfig`, `TextLabelDraggableConfig` (all currently hardcoding or misusing font size, see `_module.md`) — the same way the per-axis fixed-size fields are already standardized across every rendered-element config, rather than each file inventing its own font-sizing behavior independently.

## Reference

Every member of `HeaderConfig`, one line each:

- `HeaderConfig(closeButtonKey, minimizeButtonKey, presetBrowserKey, name, textKey, outlineMainKey, outlineAccentKey, isItalic, textHeight, textOffset, height, fixedWidth = std::nullopt, fixedHeight = std::nullopt)` — constructs the value object.
- `hasCloseButton() const` — returns whether `closeButtonKey` has a value.
- `hasMinimizeButton() const` — returns whether `minimizeButtonKey` has a value.
- `hasPresetBrowser() const` — returns whether `presetBrowserKey` has a value.
- `getCloseButtonKey() const` — dereferences `closeButtonKey`; caller must guard with `hasCloseButton()` first.
- `getMinimizeButtonKey() const` — dereferences `minimizeButtonKey`; caller must guard with `hasMinimizeButton()` first.
- `getPresetBrowserKey() const` — dereferences `presetBrowserKey`; caller must guard with `hasPresetBrowser()` first.
- `getName() const` — returns `name`, the title text.
- `getTextKey() const` — returns `textKey`; consumed (unlike `PanelConfig`'s unused trio) — see `HeaderComponent.cpp`'s `paint()`.
- `getOutlineMainKey() const` — returns `outlineMainKey`; consumed by `paint()`'s line-drawing.
- `getOutlineAccentKey() const` — returns `outlineAccentKey`; consumed by `drawHeaderBars()`.
- `isItalic() const` — returns `italic`.
- `getTextHeight() const` — returns `textHeight`; see Design reasoning, currently only affects the `drawText()` box, not font size.
- `getTextOffset() const` — returns `textOffset`, the title's left x-offset.
- `getHeight() const` — returns `height`; the single authoritative header size both `PanelComponent` and `HeaderComponent` read; see `HeaderComponent.md`.
- `getFixedWidth() const` — returns `fixedWidth` (`std::nullopt` means that axis flexes); independent of `height` above (this class's own `layoutRow()`-facing per-axis contract), currently unconsumed by any header call site.
- `getFixedHeight() const` — returns `fixedHeight`, same rule.
- `closeButtonKey`, `minimizeButtonKey`, `presetBrowserKey` *(private)* — all `std::optional`, presence-means-shown.
- `name` *(private)* — the title string.
- `textKey`, `outlineMainKey`, `outlineAccentKey` *(private)* — single-state `StateColorType` roles.
- `italic` *(private)* — whether the title renders italicised.
- `textHeight` *(private)* — see Design reasoning.
- `textOffset` *(private)* — title's left x-offset in pixels.
- `height` *(private)* — the header's fixed total height.
- `fixedWidth`, `fixedHeight` *(private)* — the shared per-axis fixed-size fields (resizes plan §4.2).
