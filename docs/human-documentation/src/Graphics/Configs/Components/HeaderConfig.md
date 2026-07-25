# HeaderConfig

## Related docs
- [`docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md`](docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md) — the component this styles; height-authority, floating-as-pushed-state, and the outlineMain/outlineAccent role split are covered there and in this file's own doc comment, not repeated here.
- [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md) — the key/`ConfigFactory` architecture this config is one instance of.
- [`docs/conventions.md`](docs/conventions.md) → "Standardized behavioral config fields" — the general convention this file's central finding motivated.
- [`docs/human-documentation/src/Graphics/Components/_module.md`](docs/human-documentation/src/Graphics/Components/_module.md) — the hardcoded-font-height entry, now covering five widgets including this one.

## Role
Visual style data for [`HeaderComponent`](docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md): optional close/minimize/preset-browser keys, the title string and its colours, and the header's own fixed height.

## Design reasoning

**`textHeight` doesn't drive the title's rendered font size — `getHeaderHeight()` does. This is the concrete example that motivated a new general convention.** `HeaderComponent::paint()` sets the title font via `.withHeight(getHeaderHeight())` (i.e. `config.getHeight()`, the header's own total pixel height), not `config.getTextHeight()`. `textHeight` only affects the `drawText()` bounding rectangle's height, which barely matters visually given top-left justification and no wrapping. **Confirmed as a real gap, not intentional design** — and specifically flagged as something worth doing *correctly and consistently* rather than patched here in isolation: this is now the motivating example for `docs/conventions.md`'s "Standardized behavioral config fields" convention. The fix direction is for a `textHeight`-equivalent field to drive actual font-size scaling identically across every text-rendering config in `Graphics/` — `HeaderConfig`, [`ButtonTextConfig`](docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md), [`ButtonIconConfig`](docs/human-documentation/src/Graphics/Configs/Components/ButtonIconConfig.md), [`MenuDropdownConfig`](docs/human-documentation/src/Graphics/Configs/Components/MenuDropdownConfig.md), [`TextLabelDraggableConfig`](docs/human-documentation/src/Graphics/Configs/Components/TextLabelDraggableConfig.md) (all currently hardcoding or misusing font size, see `_module.md`) — the same way the per-axis fixed-size fields are already standardized across every rendered-element config, rather than each file inventing its own font-sizing behavior independently.

## History & evolution

**Created by extraction from [`PanelComponent`](docs/human-documentation/src/Graphics/Components/General/PanelComponent.md) (2026-06-27).** `HeaderConfig` and [`HeaderComponent`](docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md) were both carved out of the then-monolithic `PanelComponent` in the header-panel-config session that started the whole `Configs/` subsystem (see [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md)). The header had been drawn inline by `PanelComponent`, which also owned the close/minimize buttons and worked out hits via its own `mouseUp`; pulling it into its own component + config is what let the five identical tab panels stop duplicating 15+ constructor arguments each. `HeaderComponent`'s `onClose`/`onMinimize` callbacks were made `std::function<void()>` deliberately to match the existing `ButtonComponent::onClick` pattern rather than inventing a listener interface.

**`height` is a bespoke size field predating the standardized fixed-size contract.** It is the single authoritative header height both `PanelComponent` and `HeaderComponent` read, and it is *independent* of the later per-axis `fixedWidth`/`fixedHeight` fields (resizes plan §4.2) that every rendered-element config now carries. `height` (like `MenuItemConfig::rowHeight`) is a candidate to later unify onto `fixedHeight`, but that churn was deliberately not done when the per-axis optionals were introduced.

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
- `getTextKey() const` — returns `textKey`; consumed (unlike [`PanelConfig`](docs/human-documentation/src/Graphics/Configs/Components/PanelConfig.md)'s unused trio) — see `HeaderComponent.cpp`'s `paint()`.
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

## Source files

**Documents this file:**
- [`src/Graphics/Configs/Components/HeaderConfig.h`](src/Graphics/Configs/Components/HeaderConfig.h)

**Related — source for files this doc refers to:**
- [`src/Graphics/Configs/Components/ButtonIconConfig.h`](src/Graphics/Configs/Components/ButtonIconConfig.h)
- [`src/Graphics/Configs/Components/ButtonTextConfig.h`](src/Graphics/Configs/Components/ButtonTextConfig.h)
- [`src/Graphics/Components/General/HeaderComponent.h`](src/Graphics/Components/General/HeaderComponent.h)
- [`src/Graphics/Components/General/HeaderComponent.cpp`](src/Graphics/Components/General/HeaderComponent.cpp)
- [`src/Graphics/Configs/Components/MenuDropdownConfig.h`](src/Graphics/Configs/Components/MenuDropdownConfig.h)
- [`src/Graphics/Components/General/PanelComponent.h`](src/Graphics/Components/General/PanelComponent.h)
- [`src/Graphics/Components/General/PanelComponent.cpp`](src/Graphics/Components/General/PanelComponent.cpp)
- [`src/Graphics/Configs/Components/PanelConfig.h`](src/Graphics/Configs/Components/PanelConfig.h)
- [`src/Graphics/Configs/Components/TextLabelDraggableConfig.h`](src/Graphics/Configs/Components/TextLabelDraggableConfig.h)
