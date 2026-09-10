# HeaderConfig

## Related docs
- [`docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md`](docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md) — the component this styles; height-authority, floating-as-pushed-state, and the outlineMain/outlineAccent role split are covered there and in this file's own doc comment, not repeated here.
- [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md) — the key/`ConfigFactory` architecture this config is one instance of.
- [`docs/conventions.md`](docs/conventions.md) → "Standardized behavioral config fields" — the general convention this file's central finding motivated.
- [`docs/human-documentation/src/Graphics/Components/_module.md`](docs/human-documentation/src/Graphics/Components/_module.md) — the hardcoded-font-height entry, which covered five widgets including this one; all five are now closed.

## Role
Visual style data for [`HeaderComponent`](docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md): optional close/minimize/preset-browser keys, the title string and its colours, and the header's own fixed height.

## Design reasoning

**The title font is a *ratio* of the header's own height, not a pixel value — settled 2026-07-26.** `textHeightRatio` (a `float`) multiplies `getHeight()` to give the rendered font size: `1.0` means "as tall as the header", `0.5` half that. The `drawText()` bounding rectangle follows the same computed height rather than carrying its own authored value.

**Why a ratio and not the pixel `textHeight` every other text config has.** A header's font is derived from a dimension the config already owns; a button's is not, so there is nothing for a button's font to be a fraction *of*. Making this field a ratio keeps the title proportional as the header's height changes, instead of needing two values kept in sync by hand. It is deliberately **named differently** for that reason — `docs/conventions.md`'s "Standardized behavioral config fields" is about one concept keeping one name and one meaning, so a ratio sharing the name `textHeight` with four pixel fields would break exactly the standard it looks like it is joining.

**It was a real gap rather than intentional design, and it was the last of five to close.** It was the motivating example behind `docs/conventions.md`'s **"Standardized behavioral config fields"** convention, and on 2026-07-26 that convention was applied: [`ButtonTextConfig`](docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md), [`ButtonIconConfig`](docs/human-documentation/src/Graphics/Configs/Components/ButtonIconConfig.md), [`MenuDropdownConfig`](docs/human-documentation/src/Graphics/Configs/Components/MenuDropdownConfig.md) and [`TextLabelDraggableConfig`](docs/human-documentation/src/Graphics/Configs/Components/TextLabelDraggableConfig.md) all gained a pixel `textHeight` field in one pass.

**`HeaderConfig` was deliberately excluded from that pass and settled separately, because its problem was the inverse and a field could not fix it.** The other four were missing a field; this one had `int textHeight = 11` and did not use it for the font (the font already came from `getHeaderHeight()` = `20`). Closing it meant *choosing* which value owned the font — a ruling, not a refactor, and guessing would have silently changed the header's appearance.

**The developer's ruling (2026-07-26) picked neither of the two options the question was framed around.** Rather than "font follows `textHeight`" or "font follows `getHeaderHeight()`, rename the field", the answer was to make the field a **ratio**: `1` keeps the existing derived calculation and anything else scales it, so `0.5` is 50% size. The authored value became `1.0f`, which reproduces the previous rendering exactly — both header screenshot baselines stayed at 0.00%, including the `drawText()` box growing from `11` to `20`, which turns out to be invisible under `topLeft` justification with no wrapping. The old `11` was never doing visible work.

**`buttonStripClearance` is authored spacing, so it belongs here rather than inline (added 2026-08-20).**
[`HeaderComponent`](docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md) had a bare
`+ 2` per button in `rightReservedWidth()`: clearance keeping the title text and header bars off the button
strip, intentional but stated nowhere. It moved into this config rather than being merely commented,
because layout data belongs in the config — and unlike the outline-derived inset dealt with on the same
day, this one is a designer's choice, not a measurement tracking a stroke, which is exactly the criterion
that decides between the two. The default is `2`, so no existing header changed.

## History & evolution

**Created by extraction from [`PanelComponent`](docs/human-documentation/src/Graphics/Components/General/PanelComponent.md) (2026-06-27).** `HeaderConfig` and [`HeaderComponent`](docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md) were both carved out of the then-monolithic `PanelComponent` in the header-panel-config session that started the whole `Configs/` subsystem (see [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md)). The header had been drawn inline by `PanelComponent`, which also owned the close/minimize buttons and worked out hits via its own `mouseUp`; pulling it into its own component + config is what let the five identical tab panels stop duplicating 15+ constructor arguments each. `HeaderComponent`'s `onClose`/`onMinimize` callbacks were made `std::function<void()>` deliberately to match the existing `ButtonComponent::onClick` pattern rather than inventing a listener interface.

**`height` is a bespoke size field predating the standardized fixed-size contract.** It is the single authoritative header height both `PanelComponent` and `HeaderComponent` read, and it is *independent* of the later per-axis `fixedWidth`/`fixedHeight` fields (resizes plan §4.2) that every rendered-element config now carries. `height` (like `MenuItemConfig::rowHeight`) is a candidate to later unify onto `fixedHeight`, but that churn was deliberately not done when the per-axis optionals were introduced.

## Reference

Every member of `HeaderConfig`, one line each, grouped by role.

**Constructor**
- `HeaderConfig(closeButtonKey, minimizeButtonKey, presetBrowserKey, popOutButtonKey, name, textKey, outlineMainKey, outlineAccentKey, isItalic, textHeightRatio, textOffset, height, fixedWidth = std::nullopt, fixedHeight = std::nullopt)` — constructs the value object.

**Optional-child queries** — the key's presence *is* the "is it shown" signal.
- `hasCloseButton() const` — whether `closeButtonKey` has a value.
- `hasMinimizeButton() const` — whether `minimizeButtonKey` has a value.
- `hasPresetBrowser() const` — whether `presetBrowserKey` has a value.
- `hasPopOutButton() const` — whether `popOutButtonKey` has a value; false for every registered header since 2026-09-10. A header that HAS one may still hide it per instance; see `HeaderComponent::setPopOutButtonVisible()`.
- `getPopOutButtonKey() const` — the pop-out button style. Only valid when `hasPopOutButton()`.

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
- `getTextHeightRatio() const` — `float`; multiplied by `getHeight()` to give the rendered title font size, which the `drawText()` box then follows. `1.0` in both real entries (see Design reasoning).
- `getTextOffset() const` — the title's left x-offset.

**Size getters**
- `getHeight() const` — the single authoritative header size, read by both `PanelComponent` and `HeaderComponent`; see `HeaderComponent.md`.
- `getFixedWidth() const` — `std::nullopt` means that axis flexes. Independent of `getHeight()`: this is the class's own `layoutRow()`-facing per-axis contract, and it is currently unconsumed by any header call site.
- `getFixedHeight() const` — same rule.

**Private members**
- `closeButtonKey`, `minimizeButtonKey`, `presetBrowserKey`, `popOutButtonKey` — all `std::optional`; presence means the child is BUILT. For the first three that also means shown; the pop-out is additionally gated per instance, because whether a panel has anything to pop out can change at runtime while a config key cannot.
- `name` — the title string.
- `textKey`, `outlineMainKey`, `outlineAccentKey` — single-state `StateColorType` roles.
- `italic` — whether the title renders italicised.
- `textHeightRatio` — `float`; title font height as a fraction of `height`. `1.0` in both real entries. See Design reasoning.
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
