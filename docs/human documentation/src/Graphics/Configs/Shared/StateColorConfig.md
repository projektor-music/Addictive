# StateColorConfig

## Related docs
- **Source**: [`src/Graphics/Configs/Shared/StateColorConfig.h`](../../../../../../src/Graphics/Configs/Shared/StateColorConfig.h).
- [`../_module.md`](../_module.md) — the fallback reasoning in full; this file summarizes and points there rather than duplicating.
- [`docs/plans/2026-07-04_state-color-config-refactor.md`](../../../../../../docs_old/plans/2026-07-04_state-color-config-refactor.md) — the grilled, now-implemented (2026-07-04) plan that replaced this class's old fixed base/hover/select shape with the open-ended state map described below.
- [`docs/overviews/2026-07-04_state-color-config-refactor-research-appendix.md`](../../../../../overviews/2026-07-04_state-color-config-refactor-research-appendix.md) — that plan's research appendix, including a flagged follow-up question (its A.1 section) about whether the per-component `resolveColor()` helper components now use belongs on this class instead.
- [`../../Components/_module.md`](../../Components/_module.md) — every component that reads this type; the (now-resolved) hover-state/live-repaint gap there was about *when* colours are read, independent of this file's own shape.

## Role
A named group of colours describing one visual role (background, outline, text, ...) across interaction states — the single type nearly every other config's colour fields resolve through via a `StateColorType` key.

## Design reasoning

**`base` is mandatory; any other state is an open-ended, optional addition — not a fixed triple.** Today only `Hover`/`Select` exist as `StateColorConfig::State` enum values (seeded from a full-codebase grep confirming those are the only two states any call site actually reads), but adding a fourth (e.g. a future keyboard-navigation `Focused` state) is a two-step, additive change confined entirely to this file: add the enum value, add its one-line getter. No existing role's `ConfigFactory.cpp` construction needs to change unless it opts into the new state — the same "capability now, consumer later" posture as the per-axis fixed-size fields elsewhere in this codebase.

**Every getter is guaranteed to always return a real, usable `ColorManager::Type` — callers never implement their own fallback.** A role that never defines `Hover`/`Select` in its `states` map silently resolves straight to `base` *inside* `resolve()`; there is no fallback *chain* between non-base states (`getHover()` never falls back to `getSelect()` or vice versa, only ever straight to `base`). This lets both single-state widgets (`PanelComponent`) and multi-state interactive widgets (`ButtonTextComponent`) share one type without any component needing conditional "does this config actually define X?" logic of its own.

**Why `std::map<State, ColorManager::Type>` over the old three named fields.** A `std::map` was chosen over e.g. `std::unordered_map` for consistency with every other map in this codebase (`ConfigFactory`'s own maps) and because the key set is tiny (2 today, unlikely to ever exceed ~15 per the grilling session that designed this shape) — no need for hashing, and no realistic performance concern anywhere this is called (paint-time and mouse-event-time only, never audio-thread).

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
