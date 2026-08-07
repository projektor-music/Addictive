# TextLabelStaticComponent

## Related docs
- [`docs/human-documentation/src/Graphics/Components/_module.md`](docs/human-documentation/src/Graphics/Components/_module.md) — this component is referenced there as the counter-example to the button family's hover-state/live-repaint gap.
- [`docs/human-documentation/src/Graphics/Components/BaseComponent.md`](docs/human-documentation/src/Graphics/Components/BaseComponent.md) — the folder root it derives from (a plain `BaseComponent` descendant, in `General/`).
- [`docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md) — the interactive sibling it was split *out of* (see History).
- [`docs/human-documentation/src/Graphics/Configs/Components/TextLabelStaticConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/TextLabelStaticConfig.md) — the config this component styles from.
- [`docs/conventions.md`](docs/conventions.md) → "Bool convention" and "Content vs. style — keep config count low" — `isItalic()`/`text` follow the established patterns.

## Role
A non-interactive text label — a field descriptor or similar static caption — styled by [`TextLabelStaticConfig`](docs/human-documentation/src/Graphics/Configs/Components/TextLabelStaticConfig.md) with its string content supplied at construction and updatable via `setText()`.

## Design reasoning

**Resolves its [`StateColorConfig`](docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md) fresh inside `paint()` — and that is generational, not a deliberate rule.** `paint()` calls `ConfigFactory::getInstance().getStateColorConfig(config.getTextKey())` every time it draws, rather than caching a resolved colour in a member.

That happens to be the behaviour a future live `config… = …` plus `repaint` command needs, and it is the standard the button family was later brought up to (see `_module.md`). **But it was never a considered fix for that gap.** This component was written later, once the config system had matured, and — being non-interactive, with no hover or select state to track — there was simply nothing to cache. The correct behaviour here is an accident of having no state transitions to store, not evidence of an intentional static-versus-interactive resolving rule.

**`textHeight` is a maximum here too, and the reason is consistency rather than a local defect** (2026-08-07). Unlike [`TextLabelDraggableComponent`](docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md), this component had no reported clipping — its descriptors are short and sat in adequate boxes. It was converted anyway because `textHeight` is a *standardized* field name across six configs, and `conventions.md`'s rule for those is that the meaning changes on all of them in one pass: a field that means "fixed size" on one config and "maximum" on another is precisely the divergence that convention exists to prevent. Two of the six are done; the remaining four are owed at the box-model rollout.

`paint()` now sizes its font via [`BaseComponent::resolveTextHeight()`](docs/human-documentation/src/Graphics/Components/BaseComponent.md) and draws into `getContentBounds()` rather than `getLocalBounds()`, so the label's margin is respected. Note this component draws **no outline and no background at all** — only text — so it is the one case in the box model where the border box is never painted and only the content box matters.

## History & evolution

**Created as a new widget during the [`TuningComponent`](docs/human-documentation/src/Graphics/Units/TuningComponent.md) redesign (2026-07-01, `a7d2200`).** It did not exist before then. The original `TuningComponent` (2026-06-27) laid out five draggable labels; the redesign needed a "label that is only a label" for the field descriptors, so `TextLabelStaticComponent`/`TextLabelStaticConfig` were split out of the draggable label as a separate, read-only component. This split is a case of the single-functionality granularity principle (see [`docs/human-documentation/src/Graphics/Components/_module.md`](docs/human-documentation/src/Graphics/Components/_module.md)): read-only display and interactive drag are a genuine *behavioral* difference, so they are two components, not one configurable one — exactly the `TextLabelStatic`/`TextLabelDraggable` example `conventions.md` cites for "shared widget shape vs. genuinely different behavior."

**Its paint-fresh color resolution became the standard the interactive widgets were later brought up to.** Because it was written after the config system had matured and has no interaction state to cache, it resolved its `StateColorConfig` fresh in `paint()` from the start. When the four interactive widgets' stale-cache bug was fixed (2026-07-04, `9e5666e`), the fix explicitly brought them up to *this* component's existing pattern rather than inventing one (see [`docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md)).

**Gained [`BaseComponent`](docs/human-documentation/src/Graphics/Components/BaseComponent.md) ancestry in the 2026-07-05 consolidation**, as a plain `General/` descendant.

## Reference

Every member of `TextLabelStaticComponent`, one line each:

- `TextLabelStaticComponent(ConfigKeys::TextLabelStaticType key, juce::String text)` — resolves `TextLabelStaticConfig`; `text` is per-instance content.
- `~TextLabelStaticComponent() override` — empty; default member teardown.
- `void setText(const juce::String& newText)` — updates the string and calls `repaint()`.
- `void paint(juce::Graphics&) override` — resolves `textKey` fresh every call (no caching, see Design reasoning), sets font/italics/justification from config, draws `text`.
- `void resized() override` — empty; sizing is entirely externally driven via `setBounds()` from the parent.
- `const TextLabelStaticConfig& config` *(private)* — resolved style data.
- `juce::String text` *(private)* — the displayed string, per-instance content, mutable via `setText()`.

## Source files

**Documents this file:**
- [`src/Graphics/Components/General/TextLabelStaticComponent.h`](src/Graphics/Components/General/TextLabelStaticComponent.h)
- [`src/Graphics/Components/General/TextLabelStaticComponent.cpp`](src/Graphics/Components/General/TextLabelStaticComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/BaseComponent.h`](src/Graphics/Components/BaseComponent.h)
- [`src/Graphics/Components/BaseComponent.cpp`](src/Graphics/Components/BaseComponent.cpp)
- [`src/Graphics/Components/Interactive/ButtonIconComponent.h`](src/Graphics/Components/Interactive/ButtonIconComponent.h)
- [`src/Graphics/Components/Interactive/ButtonIconComponent.cpp`](src/Graphics/Components/Interactive/ButtonIconComponent.cpp)
- [`src/Graphics/Components/Interactive/ButtonTextComponent.h`](src/Graphics/Components/Interactive/ButtonTextComponent.h)
- [`src/Graphics/Components/Interactive/ButtonTextComponent.cpp`](src/Graphics/Components/Interactive/ButtonTextComponent.cpp)
- [`src/Graphics/Components/Interactive/MenuDropdownComponent.h`](src/Graphics/Components/Interactive/MenuDropdownComponent.h)
- [`src/Graphics/Components/Interactive/MenuDropdownComponent.cpp`](src/Graphics/Components/Interactive/MenuDropdownComponent.cpp)
- [`src/Graphics/Components/Interactive/MenuItemComponent.h`](src/Graphics/Components/Interactive/MenuItemComponent.h)
- [`src/Graphics/Components/Interactive/MenuItemComponent.cpp`](src/Graphics/Components/Interactive/MenuItemComponent.cpp)
- [`src/Graphics/Configs/Shared/StateColorConfig.h`](src/Graphics/Configs/Shared/StateColorConfig.h)
- [`src/Graphics/Configs/Components/TextLabelStaticConfig.h`](src/Graphics/Configs/Components/TextLabelStaticConfig.h)
- [`src/Graphics/Units/TuningComponent.h`](src/Graphics/Units/TuningComponent.h)
- [`src/Graphics/Units/TuningComponent.cpp`](src/Graphics/Units/TuningComponent.cpp)
