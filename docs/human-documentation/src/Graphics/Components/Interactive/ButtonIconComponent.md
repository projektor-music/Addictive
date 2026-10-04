# ButtonIconComponent

## Related docs
- [`docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) — the interactive-family base this derives from; `onClick`, the mouse handlers, `hovering`/`pressed`, `currentState()`, and `resolveColor()` all live there, not on this class.
- [`docs/human-documentation/src/Graphics/Components/Interactive/ButtonTextComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonTextComponent.md) — the sibling this mirrors field-for-field (`ButtonIconConfig` mirrors `ButtonTextConfig`); see that doc and `_module.md` for why the two stay separate files even though their interaction logic is now shared via the base.
- [`docs/human-documentation/src/Graphics/Components/_module.md`](docs/human-documentation/src/Graphics/Components/_module.md) — shared open questions that apply here too: the hover-state/live-repaint gap (resolved 2026-07-04), and the hardcoded font-height gap.
- [`docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md`](docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md) — the header's close/minimize buttons are planned to migrate from `ButtonTextComponent` to this component.
- [`docs/human-documentation/src/Graphics/Configs/Components/ButtonIconConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/ButtonIconConfig.md) — the config this component styles from.
- [`docs/overviews/2026-07-04_future-architecture-snapshot.md`](docs/overviews/2026-07-04_future-architecture-snapshot.md) §2 "IconManager" — the planned fix for this component's icon glyph currently being a hardcoded literal at each construction site.

## Role
A clickable icon button with hover/pressed color states, styled by [`ButtonIconConfig`](docs/human-documentation/src/Graphics/Configs/Components/ButtonIconConfig.md) and given its icon glyph as per-instance content — the icon counterpart to [`ButtonTextComponent`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonTextComponent.md).

## Design reasoning

**Kept a separate file from `ButtonTextComponent`, even though they now share a base.** Both derive [`BaseInteractiveComponent`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md), which owns the interaction/color plumbing once; only each widget's own `paint()` content (icon vs. text) and config/content fields stay separate — the "what you see is what you edit" reasoning (see `_module.md`) now applies to the drawing code, not the mouse-handling that was lifted into the base.

**Icon is `juce::String`, not `std::string`, because it must hold a wide codepoint.** The icon is a single glyph from the `FontManager::Icon` (Phosphor) typeface's private-use-area codepoints (e.g. `juce::String::charToString((juce::juce_wchar) 0xE138)`) — not narrow text, so it needs `juce::String`'s wide-character support, unlike `ButtonTextComponent::label`, which is ordinary ASCII text and stays `std::string`.

**The icon glyph is a hardcoded literal per call site today — an identified, not-yet-executed redesign target.** Every construction site passes its own raw codepoint literal directly. See the `IconManager` proposal in `docs/overviews/2026-07-04_future-architecture-snapshot.md` for the planned fix: resolving icons by a named key through a manager (which internally calls [`FontManager`](docs/human-documentation/src/Core/Managers/FontManager.md)) instead, the same scattered-values-to-single-manager pattern already applied to colors ([`ColorManager`](docs/human-documentation/src/Core/Managers/ColorManager.md)) and fonts (`FontManager`) themselves.

## History & evolution

**Younger than its text sibling — created 2026-07-01, after the granularity split named it.** Unlike `ButtonTextComponent` (which dates to the old repo's first day as plain `Button`), `ButtonIconComponent` was added once buttons were split by role into text/icon variants under the single-functionality granularity principle (see `_module.md`). It was born into the matured config system, so it never carried the early cached-color bug its text sibling had to be fixed for.

**Its interaction/color plumbing lives on the base from the start of the base's existence (2026-07-05).** When `BaseInteractiveComponent` was introduced, `ButtonIconComponent` was one of the four widgets whose identical mouse/color bookkeeping was lifted into it, so this class owns only its icon-drawing `paint()` and its `config`/`icon` fields. See [`docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md).

**A `setIcon()` was added and removed the same day (2026-08-23), and the round trip is the point.** It was added for the envelope graph's view-mode toggle, which showed one glyph per mode. When that toggle became a one-shot fit *action* later the same day, its only caller went — and rather than leave a public setter on a shared component that nothing exercises (an invitation to use behaviour no test covers), the setter went with it. **The icon is per-instance construction content, not mutable state**, and it stays that way until something genuinely needs otherwise; re-adding it is three lines.

## Open questions / friction with Plugin-vision

- **The hardcoded-font-height gap described in `_module.md` is closed here (2026-07-26).** `paint()` now reads `config.getTextHeight()`; `ButtonIconConfig` gained the field in the same pass that gave it to the three other affected configs.
- **Icon-glyph hardcoding should route through the future `IconManager` once it exists**, rather than staying a raw literal at each call site — see Design reasoning above.

## Reference

`ButtonIconComponent`'s own members (interaction/color members are inherited from [`docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) — `onClick`, `mouseDown/Up/Enter/Exit`, `currentState()`, `resolveColor()`, `hovering`/`pressed` — and documented there, not restated here):

- `ButtonIconComponent(ConfigKeys::ButtonIconType key, const juce::String& icon)` — resolves `ButtonIconConfig`; `icon` is per-instance content; sets pointing-hand cursor and click interception.
- `void paint(juce::Graphics&) override` — draws background/outline/icon via the inherited `resolveColor()` (fresh every call, no caching) at `config.getTextHeight()`. Everything is drawn inside `getBorderBounds()` rather than `getLocalBounds()`, so the [margin](docs/human-documentation/src/Graphics/Configs/Shared/EdgeConfig.md) band stays empty; `fillAll()` specifically cannot be used, since it would flood the margin too.
- `getMarginKey() const override` — forwards `config.getMarginKey()`, which is what makes the border box differ from the local bounds at all.
- `void resized() override` — empty; sizing is entirely externally driven via `setBounds()` from the parent.
- `const ButtonIconConfig& config` *(private)* — resolved style data.
- `juce::String icon` *(private)* — the glyph, per-instance content.

## Source files

**Documents this file:**
- [`src/Graphics/Components/Interactive/ButtonIconComponent.h`](src/Graphics/Components/Interactive/ButtonIconComponent.h)
- [`src/Graphics/Components/Interactive/ButtonIconComponent.cpp`](src/Graphics/Components/Interactive/ButtonIconComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/BaseInteractiveComponent.h`](src/Graphics/Components/BaseInteractiveComponent.h)
- [`src/Graphics/Components/BaseInteractiveComponent.cpp`](src/Graphics/Components/BaseInteractiveComponent.cpp)
- [`src/Graphics/Configs/Components/ButtonIconConfig.h`](src/Graphics/Configs/Components/ButtonIconConfig.h)
- [`src/Graphics/Components/Interactive/ButtonTextComponent.h`](src/Graphics/Components/Interactive/ButtonTextComponent.h)
- [`src/Graphics/Components/Interactive/ButtonTextComponent.cpp`](src/Graphics/Components/Interactive/ButtonTextComponent.cpp)
- [`src/Core/Managers/ColorManager.h`](src/Core/Managers/ColorManager.h)
- [`src/Core/Managers/ColorManager.cpp`](src/Core/Managers/ColorManager.cpp)
- [`src/Core/Managers/FontManager.h`](src/Core/Managers/FontManager.h)
- [`src/Core/Managers/FontManager.cpp`](src/Core/Managers/FontManager.cpp)

## Toggle state (2026-10-03)

A latching config makes a click flip `toggledOn`, shown as Select and reported through `onToggle`, the same contract `ButtonTextComponent` has.

## Keyboard navigation (2026-10-04)

- A button is a leaf that Enter or Space presses and that is never stepped into, as the developer chose.
- A screen reader sees a button, or a checkable toggle when the config latches; a text button's label is also its title.
