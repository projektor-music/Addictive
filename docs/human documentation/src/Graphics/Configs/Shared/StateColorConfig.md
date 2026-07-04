# StateColorConfig

## Related docs
- **Source**: [`src/Graphics/Configs/Shared/StateColorConfig.h`](../../../../../../src/Graphics/Configs/Shared/StateColorConfig.h).
- [`../_module.md`](../_module.md) — the fallback-chain reasoning and the planned refactor, in full; this file summarizes and points there rather than duplicating.
- [`docs/plans/2026-07-04_state-color-config-refactor.md`](../../../../../plans/2026-07-04_state-color-config-refactor.md) — the approved, already-grilled plan that replaces this class's fixed base/hover/select shape with a dynamic state map. **Read this before making any change to `StateColorConfig.h`** — a shape change is already planned in detail, not open for re-litigation.
- [`../../Components/_module.md`](../../Components/_module.md) — every component that reads this type; the hover-state/live-repaint gap there is about *when* colours are read, independent of this file's own shape.

## Role
A named group of colours describing one visual role (background, outline, text, ...) across interaction states — the single type nearly every other config's colour fields resolve through via a `StateColorType` key.

## Design reasoning

**Exactly three states (base/hover/select) today, chosen to match what components actually detect via mouse events (resting / `mouseEnter`-`mouseExit` / `mouseDown`-`mouseUp`) — not treated as a permanent ceiling.** A `StateColorConfig` authored with only `base` still answers `.getHover()`/`.getSelect()` safely via fallback, which is what lets both single-state widgets (`PanelComponent`) and 3-state widgets (`ButtonTextComponent`) share one type — see `_module.md` for the full two-fold reasoning.

**A dynamic, arbitrary-state-count replacement is already planned, not speculative.** See `docs/plans/2026-07-04_state-color-config-refactor.md`: the fixed triple becomes a `std::map`-backed shape seeded with exactly the two states (`Hover`, `Select`) confirmed by a full-codebase grep to actually be read anywhere — explicitly *not* seeding speculative states like keyboard-navigation `Focused` ahead of anything that would consume them, following the same "capability now, consumer later" posture as the `resizable` flag. The plan also flattens today's chained fallback (select → hover → base) to "any unset state falls straight to base," confirmed as a behavior no-op against every one of the 61 current `ConfigFactory.cpp` entries.

## Reference

Every member of `StateColorConfig`, one line each:

- `StateColorConfig(base, hover, select)` — constructs the value object; `hover`/`select` are `std::optional<ColorManager::Type>`.
- `getBase() const` — returns `base`.
- `getHover() const` — returns `hover.value_or(base)`.
- `getSelect() const` — returns `select.value_or(getHover())` (today's chained fallback — see the planned refactor for the flattened replacement).
- `base` *(private)* — mandatory, always present.
- `hover` *(private)* — `std::optional<ColorManager::Type>`; falls back to `base`.
- `select` *(private)* — `std::optional<ColorManager::Type>`; falls back to `hover`, then `base`.
- No `resizable` field — not a rendered element with its own bounds, just a colour lookup.
