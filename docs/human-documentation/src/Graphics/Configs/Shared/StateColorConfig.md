# StateColorConfig

## Related docs
- [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md) — the fallback reasoning in full; this file summarizes and points there rather than duplicating.
- [`docs_old/plans/2026-07-04_state-color-config-refactor.md`](docs_old/plans/2026-07-04_state-color-config-refactor.md) — the grilled, now-implemented (2026-07-04) plan that replaced this class's old fixed base/hover/select shape with the open-ended state map described below.
- [`docs/overviews/2026-07-04_state-color-config-refactor-research-appendix.md`](docs/overviews/2026-07-04_state-color-config-refactor-research-appendix.md) — that plan's research appendix, including a flagged follow-up question (its A.1 section) about whether the per-component `resolveColor()` helper components now use belongs on this class instead.
- [`docs/human-documentation/src/Graphics/Components/_module.md`](docs/human-documentation/src/Graphics/Components/_module.md) — every component that reads this type; the (now-resolved) hover-state/live-repaint gap there was about *when* colours are read, independent of this file's own shape.

## Role
A named group of colours describing one visual role (background, outline, text, ...) across interaction states — the single type nearly every other config's colour fields resolve through via a `StateColorType` key.

## Design reasoning

**`base` is mandatory; any other state is an open-ended, optional addition — not a fixed triple.** Today only `Hover`/`Select` exist as `StateColorConfig::State` enum values (seeded from a full-codebase grep confirming those are the only two states any call site actually reads), but adding a fourth (e.g. a future keyboard-navigation `Focused` state) is a two-step, additive change confined entirely to this file: add the enum value, add its one-line getter. No existing role's [`ConfigFactory.cpp`](docs/human-documentation/src/Graphics/Configs/ConfigFactory.md) construction needs to change unless it opts into the new state — the same "capability now, consumer later" posture as the per-axis fixed-size fields elsewhere in this codebase.

**Every getter is guaranteed to always return a real, usable `ColorManager::Type` — callers never implement their own fallback.** A role that never defines `Hover`/`Select` in its `states` map silently resolves straight to `base` *inside* `resolve()`; there is no fallback *chain* between non-base states (`getHover()` never falls back to `getSelect()` or vice versa, only ever straight to `base`). This lets both single-state widgets ([`PanelComponent`](docs/human-documentation/src/Graphics/Components/General/PanelComponent.md)) and multi-state interactive widgets ([`ButtonTextComponent`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonTextComponent.md)) share one type without any component needing conditional "does this config actually define X?" logic of its own.

**Its `operator==` is hand-written where every other config's is `= default` (2026-08-20), and the fallback
is why.** A state absent from the map and a state set explicitly to `base` are **the same role** by this
class's own contract — resolving to `base` is the design, not an omission — so a field-by-field comparison
would report two identical roles as different. There is also a mechanical reason: the map is private with no
getter, so a caller holding only `getBase()`/`getHover()`/`getSelect()` *cannot* construct an object that
compares structurally equal to one built with an empty map. Equality therefore compares what the role
resolves to. The cost is stated rather than hidden: an explicit entry whose colour happens to equal `base`
is invisible to `==`, which is a difference no caller of this class can observe anyway.

**Why `std::map<State, ColorManager::Type>` over the old three named fields.** A `std::map` was chosen over e.g. `std::unordered_map` for consistency with every other map in this codebase (`ConfigFactory`'s own maps) and because the key set is tiny (2 today, unlikely to ever exceed ~15 per the grilling session that designed this shape) — no need for hashing, and no realistic performance concern anywhere this is called (paint-time and mouse-event-time only, never audio-thread).

## History & evolution

**Born from a real 9-field duplication, then extended past it on purpose.** Only four configs actually had the duplication a shared colour-role type removes — [`ButtonTextConfig`](docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md), [`ButtonIconConfig`](docs/human-documentation/src/Graphics/Configs/Components/ButtonIconConfig.md), [`MenuItemConfig`](docs/human-documentation/src/Graphics/Configs/Components/MenuItemConfig.md) and [`MenuDropdownConfig`](docs/human-documentation/src/Graphics/Configs/Components/MenuDropdownConfig.md), each carrying background/outline/text × base/hover/clicked, or 3×3 = 9 fields.

**The system was extended to cover every `ColorManager::Type` field in the project anyway, and not for de-duplication.** The reason is forward-looking: the intended live-tweak and skin-export tool — the day-two "Appearance object" goal, see [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md) — needs **individually named, addressable colour units**, which only a uniform key system provides. So a single-colour role like a panel outline goes through the same type as a full interactive palette.

**Rejected: tying component *behavior* to colour presence (2026-07-02 grilling).** The tempting reading of "no hover colour" is "not hoverable." It lost on a concrete argument: a config can independently omit a hover colour for its *background* but not its *outline*, and there's no sane way to resolve "is this clickable" from that without erroring or arbitrarily anointing one field the master. Visual-fallback-only sidesteps it — omitting a state colour changes only what `paint()` falls back to, never what the component listens for. This is why the `base`-fallback (Design reasoning above) is purely a *rendering* fallback.

**Abandoned: the fixed base/hover/select triple → open `std::map<State, ColorManager::Type>` (`c8c4b46`, 2026-07-04).** The fixed triple doesn't scale as more component types share the config, and the number of interaction states a role genuinely needs varies. The migration was proven safe first: all 61 `ConfigFactory` entries either set all three values or left both optional ones unset, so flattening the old select→hover→base *chain* to "any-unset→base" was a behavior no-op. Two things were deliberately kept out: **no compositing/priority system** (a component requests exactly one active state; a combination needing its own look becomes its own named `State` later), and **no keyboard-navigation input handling** (the capability to hold a `Focused`-style colour exists; nothing consumes it — the same posture as the then-unconsumed `resizable` flag). `std::map` over `std::unordered_map` for consistency with every other map in the codebase and because the key set is tiny.

**Abandoned: caching resolved colours on mouse events → resolve fresh in `paint()` (`9e5666e`, 2026-07-04).** The four hover-stateful widgets used to re-resolve `StateColorConfig` → `ColorManager::Type` → `juce::Colour` in `mouseEnter/Exit/Down/Up` and cache the result, with `paint()` only reading the cache. The defect: a future live config/skin edit plus `repaint()` would redraw **stale** colours whenever the mouse wasn't currently over the widget, because `paint()` never performed the lookup. It was never a performance concern (mouse events are low-frequency). The successor — `pressed`/`hovering` flags plus a resolve-in-`paint()` helper — matched what [`TextLabelStaticComponent`](docs/human-documentation/src/Graphics/Components/General/TextLabelStaticComponent.md) (written later) already did; the leftover "should that helper live on `StateColorConfig` itself?" question is what `StateColorConfig::getColor()` (`5d5141a`) later answered.

- 2026-09-30: `describeFields()` exposes `hover` and `select` as accessors rather than members, because they live in the private state map and read back through the base fallback.

## Reference

Every member of `StateColorConfig`, one line each:

- `enum class State { Hover, Select }` — the interaction states a role can define a colour for beyond `base`. Adding a new value here plus one new getter is the only change needed to introduce a new state project-wide.
- `explicit StateColorConfig(ColorManager::Type base, std::map<State, ColorManager::Type> states = {})` — constructs the value object; `states` defaults to empty (single-state/base-only role).
- `getBase() const` — returns `base`.
- `getHover() const` — returns `resolve(State::Hover)`.
- `getSelect() const` — returns `resolve(State::Select)`.
- `resolve(State) const` *(private)* — looks up `state` in `states`, falling back to `base` if absent. The one place the fallback guarantee above is actually implemented.
- `base` *(private)* — mandatory, always present.
- `states` *(private)* — `std::map<State, ColorManager::Type>`; states left out resolve to `base`.
- No `resizable` field — not a rendered element with its own bounds, just a colour lookup.

## Source files

**Documents this file:**
- [`src/Graphics/Configs/Shared/StateColorConfig.h`](src/Graphics/Configs/Shared/StateColorConfig.h)

**Related — source for files this doc refers to:**
- [`src/Graphics/Configs/Components/ButtonIconConfig.h`](src/Graphics/Configs/Components/ButtonIconConfig.h)
- [`src/Graphics/Components/Interactive/ButtonTextComponent.h`](src/Graphics/Components/Interactive/ButtonTextComponent.h)
- [`src/Graphics/Components/Interactive/ButtonTextComponent.cpp`](src/Graphics/Components/Interactive/ButtonTextComponent.cpp)
- [`src/Graphics/Configs/Components/ButtonTextConfig.h`](src/Graphics/Configs/Components/ButtonTextConfig.h)
- [`src/Graphics/Configs/ConfigFactory.h`](src/Graphics/Configs/ConfigFactory.h)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)
- [`src/Graphics/Configs/Components/MenuDropdownConfig.h`](src/Graphics/Configs/Components/MenuDropdownConfig.h)
- [`src/Graphics/Configs/Components/MenuItemConfig.h`](src/Graphics/Configs/Components/MenuItemConfig.h)
- [`src/Graphics/Components/General/PanelComponent.h`](src/Graphics/Components/General/PanelComponent.h)
- [`src/Graphics/Components/General/PanelComponent.cpp`](src/Graphics/Components/General/PanelComponent.cpp)
- [`src/Graphics/Components/General/TextLabelStaticComponent.h`](src/Graphics/Components/General/TextLabelStaticComponent.h)
- [`src/Graphics/Components/General/TextLabelStaticComponent.cpp`](src/Graphics/Components/General/TextLabelStaticComponent.cpp)
