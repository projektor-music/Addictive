# Configs — module doc

## Related docs
- [`../_module.md`](../_module.md) — the top-level history of why configs exist as a reference tree resolved through `ConfigFactory` at all; this file goes one level deeper into the `Configs/` subsystem itself.
- [`docs/conventions.md`](../../../../conventions.md) → "General engineering conventions" → "Single owning collection per object type (the Manager/Factory pattern)" — `ConfigFactory` is the Graphics-side instance of this named, general pattern, shared with `ColorManager`/`FontManager` elsewhere in the codebase.
- [`../Components/_module.md`](../Components/_module.md) — the consuming side: every component resolves its own config by key in its own constructor.
- [`ConfigFactory.md`](ConfigFactory.md), [`ConfigKeys.md`](ConfigKeys.md), [`Shared/StateColorConfig.md`](Shared/StateColorConfig.md) — the per-file docs for this subsystem's three infrastructure files.
- [`docs/conventions.md`](../../../../conventions.md) → "Component and config architecture" — the full mechanical spec (config immutability, `ConfigFactory` singleton ownership, folder layout, the nine key-naming rules) this file does not repeat.
- [`docs/plugin-vision.md`](../../../../plugin-vision.md) §9 "Skin / Config System" and §10 "Command Syntax" — the reason `ConfigFactory` carries setters today even though nothing calls them yet (see Open questions).
- [`docs/glossary.md`](../../../../glossary.md) — **Config**, **Key**, **ConfigFactory**, **StateColorConfig**, **Co-located (owners)** terms.

## Role
`ConfigFactory` and the config classes it vends are the single, centrally-owned store of every widget's shared visual/style data, addressable by key — the concrete mechanism behind the key-as-reference model described in `src/Graphics/_module.md`.

## Design reasoning

**`StateColorConfig`'s base→hover→select fallback chain exists for two reasons, not one.** `getHover()`/`getSelect()` fall back to `base` when constructed with `std::nullopt` for those states, so a config authored with only a `base` colour still answers every call safely. This does two things at once: (1) it lets a single `StateColorConfig` type serve both single-state widgets (`PanelComponent`, `TextLabelStaticComponent` — which only ever call `.getBase()`) and 3-state interactive widgets (`ButtonTextComponent`, `MenuItemConfig`), without needing a separate "just one colour" config type; and (2) it puts the responsibility for "what happens when a config author specifies fewer states than the component conceptually uses" onto the config/data layer, not the component. A component always calls the getter for the semantic state it cares about (`getSelect()` for a pressed button) with no conditional "does this config actually have a select colour?" logic of its own — if the author of that particular key's `StateColorConfig` only bothered to give it a `base`, the fallback silently absorbs that, rather than forcing every consuming component to guard against a missing value.

**This entire fixed-triple shape has an approved future replacement, already planned in detail.** `docs/plans/2026-07-04_state-color-config-refactor.md` documents a grilled-and-resolved refactor to a dynamic `std::map`-of-states shape (seeded with `Hover`/`Select`, since a full codebase grep confirmed those are the only two states any call site actually reads today), so an arbitrary number of interaction states can be added later (e.g. a keyboard-navigation `Focused` state, per Plugin-vision's accessibility goals) without changing `StateColorConfig`'s own shape again. That plan also flattens the current select→hover→base *chain* to "any unset state falls straight to base" — confirmed as a behavior no-op for all 61 existing `stateColorConfigs.emplace()` entries, since none of them actually rely on the chain today (each either sets all three values or leaves both optional ones unset). Treat the reasoning above as describing *today's* shape; `ConfigKeys.md`/this file should be revisited once that refactor lands.

**`ConfigFactory` already exposes a setter for every config type, even though nothing in the codebase calls one yet.** This is deliberate forward groundwork for Plugin-vision §9/§10's skin and live-command systems, both of which need to mutate stored config values at runtime — but the actual mechanism a future command (`config.HeaderConfig.backgroundColor = #1A1A2E`) would use to get there is not yet decided (see Open questions). The setters exist now simply to guarantee every config value in the factory is *editable* in principle, ahead of that mechanism being designed.

## Open questions / friction with Plugin-vision

- **No decided mechanism for turning a single-field command edit into a whole-config-replacing setter call.** Every `ConfigFactory::setXxxConfig(key, const XxxConfig&)` replaces the *entire* stored config for that key — there's no per-field setter. Plugin-vision §10's command syntax edits one field at a time (`config.HeaderConfig.backgroundColor = ...`). How a parsed single-field edit becomes a call to a whole-object setter (read current config, copy-construct a new one with one field changed, call the setter?) is unresolved — confirmed as genuinely open, not a settled plan, as of this documentation session.
- **`ConfigFactory` currently vends configs by enum key only, not by string name** — already an explicit implementation note in `docs/plugin-vision.md` §10: a string→config-name registry needs to be added to support the command parser typing `config.HeaderConfig...` as text.

## Reference

- `ConfigFactory` (`Configs/ConfigFactory.h/.cpp`) — singleton, one `std::map<KeyType, ConfigType>` per config type, alphabetically ordered per the naming conventions in `ConfigKeys.h`.
- `ConfigKeys.h` — every key enum plus the nine naming/ordering conventions (mirrored as a comment in both this file and `ConfigFactory.cpp`).
- `Configs/Components/` — one config type per `Graphics/Components/` widget, 1:1.
- `Configs/Units/` — configs for `Graphics/Units/` composites (`PresetBrowserConfig`, `TuningConfig`).
- `Configs/Shared/StateColorConfig.h` — the base/hover/select colour-role type described above; referenced by key from nearly every other config.
