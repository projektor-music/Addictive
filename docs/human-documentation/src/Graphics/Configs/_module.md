# Configs — module doc

## Related docs
- [`docs/human-documentation/src/Graphics/_module.md`](docs/human-documentation/src/Graphics/_module.md) — the top-level history of why configs exist as a reference tree resolved through `ConfigFactory` at all; this file goes one level deeper into the `Configs/` subsystem itself.
- [`docs/conventions.md`](docs/conventions.md) → "General engineering conventions" → "Single owning collection per object type (the Manager/Factory pattern)" — `ConfigFactory` is the Graphics-side instance of this named, general pattern, shared with `ColorManager`/`FontManager` elsewhere in the codebase.
- [`docs/human-documentation/src/Graphics/Components/_module.md`](docs/human-documentation/src/Graphics/Components/_module.md) — the consuming side: every component resolves its own config by key in its own constructor.
- [`docs/human-documentation/src/Graphics/Configs/ConfigFactory.md`](docs/human-documentation/src/Graphics/Configs/ConfigFactory.md), [`docs/human-documentation/src/Graphics/Configs/ConfigKeys.md`](docs/human-documentation/src/Graphics/Configs/ConfigKeys.md), [`docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md`](docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md), [`docs/human-documentation/src/Graphics/Configs/Shared/EdgeConfig.md`](docs/human-documentation/src/Graphics/Configs/Shared/EdgeConfig.md) — the per-file docs for this subsystem's four infrastructure files.
- [`docs/conventions.md`](docs/conventions.md) → "Component and config architecture" — the full mechanical spec (config immutability, `ConfigFactory` singleton ownership, folder layout, the ten key-naming rules) this file does not repeat.
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §9 "Skin / Config System" and §10 "Command Syntax" — the reason `ConfigFactory` carries setters today even though nothing calls them yet (see Open questions).
- [`docs/glossary.md`](docs/glossary.md) — **Config**, **Key**, **ConfigFactory**, **StateColorConfig**, **Co-located (owners)** terms.

## Role
[`ConfigFactory`](docs/human-documentation/src/Graphics/Configs/ConfigFactory.md) and the config classes it vends are the single, centrally-owned store of every widget's shared visual/style data, addressable by key — the concrete mechanism behind the key-as-reference model described in `src/Graphics/_module.md`.

## Design reasoning

**[`StateColorConfig`](docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md)'s fallback-to-`base` exists for two reasons, not one.** Any state other than `base` — today `Hover` and `Select` — silently resolves to `base` when a role's `StateColorConfig` doesn't define it, so a config authored with only a `base` colour still answers every call safely. Two things follow from that:

1. **One config type serves both kinds of widget.** Single-state widgets like [`PanelComponent`](docs/human-documentation/src/Graphics/Components/General/PanelComponent.md) and [`TextLabelStaticComponent`](docs/human-documentation/src/Graphics/Components/General/TextLabelStaticComponent.md) only ever call `.getBase()`; multi-state interactive ones like [`ButtonTextComponent`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonTextComponent.md) and [`MenuItemConfig`](docs/human-documentation/src/Graphics/Configs/Components/MenuItemConfig.md) use the rest. No separate "just one colour" config type is needed.
2. **The data layer owns the under-specification problem, not the component.** A component always calls the getter for the semantic state it cares about — `getSelect()` for a pressed button — with no "does this config actually *have* a select colour?" branch of its own. If that key's author only supplied a `base`, the fallback absorbs it silently, instead of every consuming component guarding against a missing value.

**The fixed base/hover/select triple became an open-ended `std::map<State, ColorManager::Type>`** (`docs/plans/2026-07-04_state-color-config-refactor.md`, implemented 2026-07-04). `StateColorConfig::State` is seeded with exactly `Hover` and `Select` — the only two states any call site actually read, confirmed by a full-codebase grep before the refactor — but further interaction states can be added later as an additive, two-step change confined to `StateColorConfig.h`, with no existing role's `ConfigFactory.cpp` construction touched. A keyboard-navigation `Focused` state, per Plugin-vision's accessibility goals, is the expected next one.

The same refactor flattened the old select→hover→base *chain* into "any unset state falls straight to base." That was a behaviour no-op for all 61 `stateColorConfigs.emplace()` entries existing at the time, since none relied on the chain — each either set all three values or left both optional ones unset. See `Shared/StateColorConfig.md` for the implemented shape.

**Every config carries `operator==`, and all but one are `= default` (2026-08-20).** The project is C++20,
so field-by-field equality is one line per class rather than a hand-written comparison. It exists because
comparing configs *by getter* does not survive the config growing: `ConfigFactoryTests` named each field it
checked, so when the box-model rollout appended margin and padding keys after the last field those
assertions knew about, **eight of the sixteen families quietly stopped round-tripping what they claimed** —
a serialization bug in a margin key would have passed. A whole-object comparison is immune to the next
field added, which is the actual failure mode.

Equality means **same stored fields**, not "renders the same". Two configs that resolve to identical pixels
through different fields are unequal, and that is what a round-trip assertion needs.
[`StateColorConfig`](docs/human-documentation/src/Graphics/Configs/Shared/StateColorConfig.md) is the single
exception, for a reason particular to it — see its own doc.

**`ConfigFactory` already exposes a setter for every config type, even though nothing in the codebase calls one yet.** This is deliberate forward groundwork for Plugin-vision §9/§10's skin and live-command systems, both of which need to mutate stored config values at runtime — but the actual mechanism a future command (`config.HeaderConfig.backgroundColor = #1A1A2E`) would use to get there is not yet decided (see Open questions). The setters exist now simply to guarantee every config value in the factory is *editable* in principle, ahead of that mechanism being designed.

## History & evolution

The config system is the answer to a specific pain, and the shared arc below is *why* every leaf config in this subsystem exists at all — the per-file docs' History sections record only what's specific to each type and link back here for this story.

### Where configs came from

**Reactive origin: hardcoded values and edit-recompile churn (2025 → 2026-06-27).** In the earliest phase every style value was "hardcoded into place as it was needed," and each component implemented its own positioning *and* its own configuration logic inside itself. Two costs made that untenable: the arrangement was "massively unmaintainable," and tweaking the interface meant "massive numbers of small code changes and many recompilations." The concrete trigger was [`PanelComponent`](docs/human-documentation/src/Graphics/Components/General/PanelComponent.md) — [`PluginEditor`](docs/human-documentation/src/PluginEditor.md) built **7 of them inline with 15+ arguments each**, five tab panels identical but for their header text. That single duplication drove the 2026-06-27 header-panel-config session, which both pulled styling out into typed config objects *and* motivated the inheritance-based component structure (the same refactor produced both — pulling positioning/config *out* of individual components was the shared goal).

**Rejected: a third shared-style config layer.** With five tab panels sharing one look, the obvious move was a third struct holding the shared style above [`HeaderConfig`](docs/human-documentation/src/Graphics/Configs/Components/HeaderConfig.md)/[`PanelConfig`](docs/human-documentation/src/Graphics/Configs/Components/PanelConfig.md). It was considered and rejected: `ConfigFactory` already removes the duplication by holding *one* config instance that all five panels reference by key, so a shared-style struct "would just move the duplication one level up without removing it." This is the origin of the one-instance-per-key model the whole subsystem still rests on.

**Continuity with a day-two goal.** The skin/"Appearance object" idea — user-editable colours-by-role plus small style parameters — has been fixed since the *second day* of the project (the 2025 old-repo Obsidian vault; `GraphicsImporter` landed 2025-10-27, one day after the project started). Everything here — [`ColorManager`](docs/human-documentation/src/Core/Managers/ColorManager.md) roles, `StateColorConfig`, the rebuild-and-repaint skin-reload model — is a continuation of that goal, not a fresh 2026 invention. See [`docs/human-documentation/src/Graphics/_module.md`](docs/human-documentation/src/Graphics/_module.md).

### What earns a config entry today

**Reactive → proactive (2026, AI-assisted phase).** The shift was realizing you can extract configuration *from* functionality and push it to a separate part of the plugin — which "then opened the door for it being **editable**." So config extraction solves two things at once: it kills the recompile churn *and* unlocks the day-two live-tweak/skin-export goal. The subsystem is now "fully proactively" fed: new functionality that *deserves it* is built into `ConfigFactory` up front rather than hardcoded and extracted later.

**The "deserves it" filter is a priority stack, not "skinnable = in."** What earns a config entry, in order:

1. **Primary — developer live-tweak benefit.** Literally: "would future-me benefit from being able to set this in a live-tweaking setting?" Does exposing it speed up the developer's own design iteration?
2. **Secondary — future-user benefit, bounded.** Positioning is excluded, because "user modification can quickly get out of hand"; scale is mostly excluded.
3. **Pragmatic vetoes, which override even a "yes."** Keep the entry count as small as possible — final builds get a de-duplication pass once a default design exists — and keep structural or behavioural assignments recompilation-only, even where the developer would *like* to tweak them. Keyboard navigation and the menu system both sit here.

So **"I'd like to edit it" is necessary but not sufficient.** (The standardized margin/padding config fields of Chapter 4.4 — see [`docs/conventions.md`](docs/conventions.md) → "Standardized behavioral config fields" — are a *reactive* exception to the proactive era: they arose from concrete rendering problems, like text not fitting the tuning drag-labels, rather than from the config surface proactively reaching the next property class.)

### Consequences beyond this folder

**Config-growth pushed a Core-side structural decision.** Making config *editable* requires an "input surface" — the place in the plugin where edits are entered. Under the earlier seam-split manager architecture (managers split into multiple files for clearer, independently-editable seams) that surface "would maybe mean another file added"; so the interface's growth toward editability actively pushed toward keeping the managers *mostly in one file*. Interface pressure drove a Core-side consolidation — a genuine cross-module cause; the manager split→consolidate reversal and its own two-sided reasoning belong to the future `Core/Managers` History doc.

**Provisional pending the demo.** The whole subsystem's shape — the `ConfigFactory` singleton, the map-per-type store, holding configs by `const&` — was pattern-matched, not weighed against alternatives (see [`docs/human-documentation/src/Graphics/Configs/ConfigFactory.md`](docs/human-documentation/src/Graphics/Configs/ConfigFactory.md)). The developer works vision-first and settles deep technical decisions later, with the finished demo as the designated checkpoint to evaluate which systems actually hold up. So record these as the *current* rationale with the demo as an intended re-evaluation point, not as final architecture. The developer picks the extensible option *within* a decision while holding the decision itself open to demo-time revision — the two coexist. See [`docs/plugin-vision.md`](docs/plugin-vision.md) §1, where this vision-first / go-&-fix-later / demo-is-the-checkpoint methodology is stated as the project's development approach.

## Open questions / friction with Plugin-vision

- **No decided mechanism for turning a single-field command edit into a whole-config-replacing setter call.** Every `ConfigFactory::setXxxConfig(key, const XxxConfig&)` replaces the *entire* stored config for that key — there's no per-field setter. Plugin-vision §10's command syntax edits one field at a time (`config.HeaderConfig.backgroundColor = ...`). How a parsed single-field edit becomes a call to a whole-object setter — read the current config, copy-construct a new one with the single field changed, then call the setter? — is unresolved. **Confirmed with the developer as genuinely open, not a settled plan.**
- **`ConfigFactory` currently vends configs by enum key only, not by string name** — already an explicit implementation note in `docs/plugin-vision.md` §10: a string→config-name registry needs to be added to support the command parser typing `config.HeaderConfig...` as text.

## Reference

- `ConfigFactory` (`Configs/ConfigFactory.h/.cpp`) — singleton, one `std::map<KeyType, ConfigType>` per config type, alphabetically ordered per the naming conventions in [`ConfigKeys.h`](docs/human-documentation/src/Graphics/Configs/ConfigKeys.md).
- `ConfigKeys.h` — every key enum plus the ten naming/ordering conventions (mirrored as a comment at the top of that file; `ConfigFactory.cpp` carries only rule 1's ordering half, not the full list).
- `Configs/Components/` — one config type per `Graphics/Components/` widget, 1:1.
- `Configs/Units/` — configs for `Graphics/Units/` composites ([`PresetBrowserConfig`](docs/human-documentation/src/Graphics/Configs/Units/PresetBrowserConfig.md), [`TuningConfig`](docs/human-documentation/src/Graphics/Configs/Units/TuningConfig.md)).
- `Configs/Shared/StateColorConfig.h` — the base + open-ended-state colour-role type described above; referenced by key from nearly every other config.
- `Configs/Shared/EdgeConfig.h` — [four per-edge ints](docs/human-documentation/src/Graphics/Configs/Shared/EdgeConfig.md) with CSS-style 0/1/2/4-argument shorthands, keyed by `ConfigKeys::EdgeType`; the margin/padding box model owning configs point at via optional `marginKey`/`paddingKey` fields. `Shared/`'s membership test is "referenced by key from many unrelated configs," which both files pass for different reasons — one is a colour role, one is a geometry value, and neither belongs to a single component.
- **Two configs live outside this folder**, both under `src/Generate/Overtone/`, next to the generator-specific components they configure rather than in the reusable library (settled 2026-07-26): [`HarmonicEditorConfig`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditorConfig.md) and [`OvertoneConfig`](docs/human-documentation/src/Generate/Overtone/OvertoneConfig.md). Their keys still live in `ConfigKeys.h` and both are still vended by `ConfigFactory` like every other config, so the only visible consequence is two `Generate/`-rooted `#include`s in `ConfigFactory.h`.
- **`OvertoneConfig` is the folder's one example of a child key pointing at a *base class's* config** rather than at a composed child's. `OvertoneComponent` derives `PanelComponent`, so it needs a `PanelConfig` as well as its own; holding the panel key here keeps its construction site to one key and passes `getPanelKey()` up to the base. Same mechanism as `TuningConfig`'s four child keys, opposite direction — inheritance rather than composition.

## Source files

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/Interactive/ButtonTextComponent.h`](src/Graphics/Components/Interactive/ButtonTextComponent.h)
- [`src/Graphics/Components/Interactive/ButtonTextComponent.cpp`](src/Graphics/Components/Interactive/ButtonTextComponent.cpp)
- [`src/Core/Managers/ColorManager.h`](src/Core/Managers/ColorManager.h)
- [`src/Core/Managers/ColorManager.cpp`](src/Core/Managers/ColorManager.cpp)
- [`src/Graphics/Configs/ConfigFactory.h`](src/Graphics/Configs/ConfigFactory.h)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)
- [`src/Graphics/Configs/ConfigKeys.h`](src/Graphics/Configs/ConfigKeys.h)
- [`src/Graphics/Configs/Components/HeaderConfig.h`](src/Graphics/Configs/Components/HeaderConfig.h)
- [`src/Graphics/Configs/Components/MenuItemConfig.h`](src/Graphics/Configs/Components/MenuItemConfig.h)
- [`src/Graphics/Components/General/PanelComponent.h`](src/Graphics/Components/General/PanelComponent.h)
- [`src/Graphics/Components/General/PanelComponent.cpp`](src/Graphics/Components/General/PanelComponent.cpp)
- [`src/Graphics/Configs/Components/PanelConfig.h`](src/Graphics/Configs/Components/PanelConfig.h)
- [`src/PluginEditor.h`](src/PluginEditor.h)
- [`src/PluginEditor.cpp`](src/PluginEditor.cpp)
- [`src/Graphics/Configs/Units/PresetBrowserConfig.h`](src/Graphics/Configs/Units/PresetBrowserConfig.h)
- [`src/Graphics/Configs/Shared/StateColorConfig.h`](src/Graphics/Configs/Shared/StateColorConfig.h)
- [`src/Graphics/Configs/Shared/EdgeConfig.h`](src/Graphics/Configs/Shared/EdgeConfig.h)
- [`src/Graphics/Components/General/TextLabelStaticComponent.h`](src/Graphics/Components/General/TextLabelStaticComponent.h)
- [`src/Graphics/Components/General/TextLabelStaticComponent.cpp`](src/Graphics/Components/General/TextLabelStaticComponent.cpp)
- [`src/Graphics/Configs/Units/TuningConfig.h`](src/Graphics/Configs/Units/TuningConfig.h)
- [`src/Generate/Overtone/Units/HarmonicEditorConfig.h`](src/Generate/Overtone/Units/HarmonicEditorConfig.h)
- [`src/Generate/Overtone/OvertoneConfig.h`](src/Generate/Overtone/OvertoneConfig.h)
