# ButtonTextComponent

## Related docs
- [`docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) — the interactive-family base this now derives from; `onClick`, the mouse handlers, `hovering`/`pressed`, `currentState()`, and `resolveColor()` all live there, not on this class.
- [`docs/human-documentation/src/Graphics/Components/_module.md`](docs/human-documentation/src/Graphics/Components/_module.md) — two shared points that apply directly to this file: (1) why near-identical widgets like this one and `ButtonIconComponent` are kept as separate files even though their *interaction* logic is now shared via the base; (2) the hover-stateful-widgets/live-command-repaint gap this component used to have, resolved 2026-07-04.
- [`docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md`](docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md) — the primary consumer today (close/minimize buttons); notes the plan to migrate those two specific uses to `ButtonIconComponent`.
- [`docs/human-documentation/src/Graphics/Components/Interactive/ButtonIconComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonIconComponent.md) — the sibling this mirrors field-for-field.
- [`docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md) — the config this component styles from.
- [`docs/conventions.md`](docs/conventions.md) → "Content vs. style — keep config count low" — why `label` is a constructor argument rather than living on `ButtonTextConfig`.

## Role
A clickable text-label button with hover/pressed color states, styled by [`ButtonTextConfig`](docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md) and given its label as per-instance content.

## Design reasoning

**Kept a separate file from [`ButtonIconComponent`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonIconComponent.md), even though they now share a base.** As of the 2026-07-05 consolidation the two *do* share their interaction/color bookkeeping — both derive [`BaseInteractiveComponent`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md), which owns the mouse handlers, `hovering`/`pressed`, `onClick`, `currentState()`, and `resolveColor()` once. What stays separate is only each widget's own `paint()` content (text vs. icon) and its config/content fields — the "what you see is what you edit" duplication (see `_module.md`) is now scoped to the drawing code, not the interaction plumbing. So the earlier framing ("nearly identical mouse-handling is accepted duplication") is superseded: that duplication was removed into the base; what remains separate is deliberate.

**Label is `std::string`, not `juce::String`.** A text-label button's content is ordinary narrow text, so `std::string` is sufficient — unlike `ButtonIconComponent`'s `juce::String`, which specifically needs to hold single Private-Use-Area codepoints from [`FontManager`](docs/human-documentation/src/Core/Managers/FontManager.md)'s icon typeface that don't fit `std::string`/`char`.

## Open questions / friction with Plugin-vision

- ~~**Shared the hover-state/live-repaint gap described in `_module.md`.**~~ **Resolved 2026-07-04**:
  `paint()` now calls a private `resolveColor()` helper fresh every call instead of reading cached
  `current*` members — see the module doc.
- **Shares the hardcoded-font-height gap described in `_module.md`.** `paint()` hardcodes `.withHeight(14.0f)` instead of reading it from `ButtonTextConfig` — confirmed as a gap, not intentional; font height should become a config field like `outlineWidth`/`outlineRounding`.

## History & evolution

**One of the oldest widgets in the project** — its header still carries a `Created: 26 Oct 2025` stamp, the day the old `projektor-music/Addictive` repo began, and `Button` was one of only a handful of `Graphics/` classes that ever had a real consumer in that repo (the shape-primitive taxonomy around it was never built — see [`docs/human-documentation/src/Graphics/Components/BaseComponent.md`](docs/human-documentation/src/Graphics/Components/BaseComponent.md) and `_module.md`). It was later renamed from the plain `Button` to `ButtonTextComponent` when the single-functionality granularity principle split buttons by role (`Button` → `ButtonText`/`ButtonIcon`).

**Its mouse/color bookkeeping was cached, then fixed, then lifted to a base (2026-07-04 → 2026-07-05).** It originally cached resolved colors on mouse events (`current*` members), which a live skin edit would render stale; the fix (`9e5666e`, 2026-07-04) replaced the cache with `pressed`/`hovering` flags + a `resolveColor()` helper called fresh from `paint()`, matching [`TextLabelStaticComponent`](docs/human-documentation/src/Graphics/Components/General/TextLabelStaticComponent.md)'s existing pattern. The 2026-07-05 consolidation then moved that now-common bookkeeping up into `BaseInteractiveComponent`, so this class shed the flags, handlers, and helper entirely — they were confirmed byte-for-byte identical across the four interactive widgets before being lifted. See [`docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) for the full arc.

## Reference

`ButtonTextComponent`'s own members (interaction/color members are inherited from [`docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md) — `onClick`, `mouseDown/Up/Enter/Exit`, `currentState()`, `resolveColor()`, `hovering`/`pressed` — and documented there, not restated here):

- `ButtonTextComponent(ConfigKeys::ButtonTextType key, const std::string& label)` — resolves `ButtonTextConfig`; `label` is per-instance content; sets pointing-hand cursor and click interception.
- `~ButtonTextComponent() override` — empty; default member teardown.
- `void paint(juce::Graphics&) override` — draws background/outline/label via the inherited `resolveColor()` (fresh every call, no caching) with `.withHeight(14.0f)` hardcoded.
- `void resized() override` — empty; sizing is entirely externally driven via `setBounds()` from the parent; the button has no internal layout of its own.
- `const ButtonTextConfig& config` *(private)* — resolved style data.
- `std::string label` *(private)* — the button text, per-instance content.

## Source files

**Documents this file:**
- [`src/Graphics/Components/Interactive/ButtonTextComponent.h`](src/Graphics/Components/Interactive/ButtonTextComponent.h)
- [`src/Graphics/Components/Interactive/ButtonTextComponent.cpp`](src/Graphics/Components/Interactive/ButtonTextComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/BaseInteractiveComponent.h`](src/Graphics/Components/BaseInteractiveComponent.h)
- [`src/Graphics/Components/BaseInteractiveComponent.cpp`](src/Graphics/Components/BaseInteractiveComponent.cpp)
- [`src/Graphics/Components/Interactive/ButtonIconComponent.h`](src/Graphics/Components/Interactive/ButtonIconComponent.h)
- [`src/Graphics/Components/Interactive/ButtonIconComponent.cpp`](src/Graphics/Components/Interactive/ButtonIconComponent.cpp)
- [`src/Graphics/Configs/Components/ButtonTextConfig.h`](src/Graphics/Configs/Components/ButtonTextConfig.h)
- [`src/Core/Managers/FontManager.h`](src/Core/Managers/FontManager.h)
- [`src/Core/Managers/FontManager.cpp`](src/Core/Managers/FontManager.cpp)
- [`src/Graphics/Components/General/TextLabelStaticComponent.h`](src/Graphics/Components/General/TextLabelStaticComponent.h)
- [`src/Graphics/Components/General/TextLabelStaticComponent.cpp`](src/Graphics/Components/General/TextLabelStaticComponent.cpp)
