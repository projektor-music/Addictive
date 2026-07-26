# HeaderConfig

## Related docs
- [`docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md`](docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md) — the component this styles; height-authority, floating-as-pushed-state, and the outlineMain/outlineAccent role split are covered there and in this file's own doc comment, not repeated here.
- [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md) — the key/`ConfigFactory` architecture this config is one instance of.
- [`docs/conventions.md`](docs/conventions.md) → "Standardized behavioral config fields" — the general convention this file's central finding motivated.
- [`docs/human-documentation/src/Graphics/Components/_module.md`](docs/human-documentation/src/Graphics/Components/_module.md) — the hardcoded-font-height entry, now covering five widgets including this one.

## Role
Visual style data for [`HeaderComponent`](docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md): optional close/minimize/preset-browser keys, the title string and its colours, and the header's own fixed height.

## Design reasoning

**`textHeight` doesn't drive the title's rendered font size — `getHeaderHeight()` does.** `HeaderComponent::paint()` sets the title font via `.withHeight(getHeaderHeight())`, i.e. `config.getHeight()`, the header's own total pixel height — not `config.getTextHeight()`. What `textHeight` actually affects is the `drawText()` bounding rectangle's height, which barely matters visually given top-left justification and no wrapping.

**Confirmed as a real gap rather than intentional design**, and it is now the **only** one left of the five. It was the motivating example behind `docs/conventions.md`'s **"Standardized behavioral config fields"** convention, and on 2026-07-26 that convention was applied: [`ButtonTextConfig`](docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md), [`ButtonIconConfig`](docs/human-documentation/src/Graphics/Configs/Components/ButtonIconConfig.md), [`MenuDropdownConfig`](docs/human-documentation/src/Graphics/Configs/Components/MenuDropdownConfig.md) and [`TextLabelDraggableConfig`](docs/human-documentation/src/Graphics/Configs/Components/TextLabelDraggableConfig.md) all gained a `textHeight` field in one pass.

**`HeaderConfig` was deliberately excluded from that pass, because its problem is the inverse and a field cannot fix it.** The other four were missing a field; this one has the field and does not use it for the font. Closing it means *choosing* whether the title font should follow `textHeight` (making the field mean what it says, but changing how the header renders) or `getHeaderHeight()` (making the current behaviour explicit, and demoting `textHeight` to a bounding-box-only value that should then be renamed). **That is a ruling, not a refactor**, and guessing it would silently change the header's appearance — so it waits for a decision rather than being swept along with the mechanical four.

## History & evolution

**Created by extraction from [`PanelComponent`](docs/human-documentation/src/Graphics/Components/General/PanelComponent.md) (2026-06-27).** `HeaderConfig` and [`HeaderComponent`](docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md) were both carved out of the then-monolithic `PanelComponent` in the header-panel-config session that started the whole `Configs/` subsystem (see [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md)). The header had been drawn inline by `PanelComponent`, which also owned the close/minimize buttons and worked out hits via its own `mouseUp`; pulling it into its own component + config is what let the five identical tab panels stop duplicating 15+ constructor arguments each. `HeaderComponent`'s `onClose`/`onMinimize` callbacks were made `std::function<void()>` deliberately to match the existing `ButtonComponent::onClick` pattern rather than inventing a listener interface.

**`height` is a bespoke size field predating the standardized fixed-size contract.** It is the single authoritative header height both `PanelComponent` and `HeaderComponent` read, and it is *independent* of the later per-axis `fixedWidth`/`fixedHeight` fields (resizes plan §4.2) that every rendered-element config now carries. `height` (like `MenuItemConfig::rowHeight`) is a candidate to later unify onto `fixedHeight`, but that churn was deliberately not done when the per-axis optionals were introduced.

## Reference

Every member of `HeaderConfig`, one line each, grouped by role.

**Constructor**
- `HeaderConfig(closeButtonKey, minimizeButtonKey, presetBrowserKey, name, textKey, outlineMainKey, outlineAccentKey, isItalic, textHeight, textOffset, height, fixedWidth = std::nullopt, fixedHeight = std::nullopt)` — constructs the value object.

**Optional-child queries** — the key's presence *is* the "is it shown" signal.
- `hasCloseButton() const` — whether `closeButtonKey` has a value.
- `hasMinimizeButton() const` — whether `minimizeButtonKey` has a value.
- `hasPresetBrowser() const` — whether `presetBrowserKey` has a value.

**Child-key getters** — each dereferences its optional, so guard with the matching `has…()` first.
- `getCloseButtonKey() const`
- `getMinimizeButtonKey() const`
- `getPresetBrowserKey() const`

**Content and style getters**
- `getName() const` — the title text.
- `getTextKey() const` — consumed by `HeaderComponent.cpp`'s `paint()`, unlike [`PanelConfig`](docs/human-documentation/src/Graphics/Configs/Components/PanelConfig.md)'s unused trio.
- `getOutlineMainKey() const` — consumed by `paint()`'s line-drawing.
- `getOutlineAccentKey() const` — consumed by `drawHeaderBars()`.
- `isItalic() const` — whether the title renders italicised.
- `getTextHeight() const` — currently affects only the `drawText()` box, not font size (see Design reasoning).
- `getTextOffset() const` — the title's left x-offset.

**Size getters**
- `getHeight() const` — the single authoritative header size, read by both `PanelComponent` and `HeaderComponent`; see `HeaderComponent.md`.
- `getFixedWidth() const` — `std::nullopt` means that axis flexes. Independent of `getHeight()`: this is the class's own `layoutRow()`-facing per-axis contract, and it is currently unconsumed by any header call site.
- `getFixedHeight() const` — same rule.

**Private members**
- `closeButtonKey`, `minimizeButtonKey`, `presetBrowserKey` — all `std::optional`; presence means shown.
- `name` — the title string.
- `textKey`, `outlineMainKey`, `outlineAccentKey` — single-state `StateColorType` roles.
- `italic` — whether the title renders italicised.
- `textHeight` — see Design reasoning.
- `textOffset` — title's left x-offset in pixels.
- `height` — the header's fixed total height.
- `fixedWidth`, `fixedHeight` — the shared per-axis fixed-size fields (resizes plan §4.2).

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
