# PresetBrowserComponent

## Related docs
- [`docs/human-documentation/src/Graphics/Units/_module.md`](docs/human-documentation/src/Graphics/Units/_module.md) — the now-removed `registry` field's connection to the newly-captured, undesigned randomization system.
- [`docs/human-documentation/src/Graphics/Configs/Units/PresetBrowserConfig.md`](docs/human-documentation/src/Graphics/Configs/Units/PresetBrowserConfig.md) — the purely compositional config this pairs with (no colours of its own).
- [`docs/human-documentation/src/Graphics/Units/TuningComponent.md`](docs/human-documentation/src/Graphics/Units/TuningComponent.md) — the sibling Unit with a mandatory, immediately-consumed registry reference — the contrasting case this file's removed, never-consumed one used to be.
- [`docs/overviews/2026-07-04_future-architecture-snapshot.md`](docs/overviews/2026-07-04_future-architecture-snapshot.md) — `IconManager`; this file hardcodes its own back/forward/menu icon glyphs as raw Phosphor codepoints.

## Role
A back/forward/menu icon-button cluster plus a preset-name dropdown, composed from [`ButtonIconComponent`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonIconComponent.md) and [`MenuDropdownComponent`](docs/human-documentation/src/Graphics/Components/Interactive/MenuDropdownComponent.md) — the header-hosted (or standalone) preset browser widget.

## Design reasoning

**`registry` was unused speculative groundwork — removed 2026-07-04.** The constructor used to accept `ParameterRegistry* registry = nullptr`, stored on the component but never read anywhere. Investigating this surfaced that it was placeholder groundwork for an undesigned future randomization system (see `_module.md` and the "Randomization (OPEN)" section in `docs/plugin-vision.md` §7). Per `docs/plans/2026-07-04_state-color-config-refactor.md` Phase 3.1, the field/parameter was deleted rather than left as unconsumed groundwork; it will be re-added once randomization is actually designed and it's clear what shape the dependency should take.

**`paint()` is empty — matches [`PresetBrowserConfig`](docs/human-documentation/src/Graphics/Configs/Units/PresetBrowserConfig.md) holding no colours of its own.** This Unit draws nothing itself; its entire visual identity comes from its composed children.

**Derives [`BaseComponent`](docs/human-documentation/src/Graphics/Components/BaseComponent.md) directly (2026-07-09, resizes plan Chapter 1) — there is deliberately no `BaseUnit` intermediate.** Same migration as [`TuningComponent`](docs/human-documentation/src/Graphics/Units/TuningComponent.md)'s, same reasoning (see `TuningComponent.md`): the shared fixed-size contract, two one-line forwards to `PresetBrowserConfig`'s `fixedWidth`/`fixedHeight` fields (`std::optional<int>` since resizes plan §4.2; `isResizable()` is derived from these, non-virtual, not forwarded), and `applyFixedSizeFromConfig()` at the end of the constructor. Its two real host call sites ([`PluginEditor`](docs/human-documentation/src/PluginEditor.md)'s tab row, [`HeaderComponent`](docs/human-documentation/src/Graphics/Components/General/HeaderComponent.md)'s header row) still do their own hand-written `getFixedWidth()` reads (now dereferencing the optional, since both are always set) rather than a `layoutRow()` call — retrofitting them is the resizes plan's explicitly optional stretch scope, not part of the migration.

## History & evolution

**Deleted: the stored-but-never-read `ParameterRegistry*` (`9e5666e`, 2026-07-04).** The constructor used to accept `ParameterRegistry* registry = nullptr`, held on the component, read nowhere. Investigating *why* it existed found it was speculative groundwork for a **randomization system that had not been designed** (now [`docs/plugin-vision.md`](docs/plugin-vision.md) §7's "Randomization (OPEN)"). The reasoning generalizes and is the point worth keeping: the project *does* tolerate groundwork ahead of its consumer (the `resizable` flag lived unconsumed for six weeks and was kept) — but here there was **no consuming logic anywhere and no near-term design**, so it was deleted outright, with explicit intent to re-add once randomization is actually designed and the dependency's shape is clear. This is the same "capability now, consumer later" judgement applied in the *other* direction: keep groundwork when a consumer is coming, drop it when none is.

**A lesson landed alongside it:** the plan asserted no call site passed a real registry pointer, but `PluginEditor.cpp` did — so a call-site claim made during a planning session needs re-verifying at implementation time, not trusted.

**Fixed-size migration + `BaseComponent` (2026-07-09, resizes plan Chapter 1).** Like `TuningComponent`, the browser's size authority moved into its config (`PresetBrowserConfig` gained `fixedWidth`/`fixedHeight`; the `28` height was the value the screenshot harness had been hardcoding per entry) and it derived `BaseComponent` for the shared fixed-size contract — see the Design reasoning above and [`docs/human-documentation/src/Graphics/Configs/Units/PresetBrowserConfig.md`](docs/human-documentation/src/Graphics/Configs/Units/PresetBrowserConfig.md)'s History.

## Reference

Every member of `PresetBrowserComponent`, one line each:

- `explicit PresetBrowserComponent(ConfigKeys::PresetType type)` — see Design reasoning re: the removed `registry` parameter; builds back/forward/menu `ButtonIconComponent`s and the preset `MenuDropdownComponent`; ends with `applyFixedSizeFromConfig()` (after the children exist — `setSize()` fires `resized()` immediately).
- `~PresetBrowserComponent() override` — empty; default member teardown.
- `std::function<void()> onBack`, `onForward`, `onMenu` — forwarded from the composed `ButtonIconComponent`s' `onClick`.
- `std::function<void(int)> onPresetSelected` — forwarded from the composed `MenuDropdownComponent`'s `onSelect`.
- `void paint(juce::Graphics&) override` — empty; this Unit draws nothing itself (see Design reasoning).
- `void resized() override` — lays out back/forward on the left, menu on the right, the preset dropdown filling the remaining space.
- `getFixedWidth()` / `getFixedHeight()` `const override` — the `BaseComponent` contract (`std::optional<int>` since resizes plan §4.2), each a one-line forward to the matching `PresetBrowserConfig` field (added 2026-07-09, resizes plan Chapter 1). No `isResizable()` override any more — derived, non-virtual, on `BaseComponent`.
- `const PresetBrowserConfig& config` *(private)* — resolved style data.
- `std::unique_ptr<ButtonIconComponent> backButton`, `forwardButton`, `menuButton` *(private)* — the three icon buttons; back/forward/menu glyphs (`0xE138`, `0xE13A`, `0xE2F0`) are hardcoded Phosphor codepoint literals at construction — the `IconManager` candidate fix applies here too.
- `std::unique_ptr<MenuDropdownComponent> presetDropdown` *(private)* — the preset-name dropdown.

## Source files

**Documents this file:**
- [`src/Graphics/Units/PresetBrowserComponent.h`](src/Graphics/Units/PresetBrowserComponent.h)
- [`src/Graphics/Units/PresetBrowserComponent.cpp`](src/Graphics/Units/PresetBrowserComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/BaseComponent.h`](src/Graphics/Components/BaseComponent.h)
- [`src/Graphics/Components/BaseComponent.cpp`](src/Graphics/Components/BaseComponent.cpp)
- [`src/Graphics/Components/Interactive/ButtonIconComponent.h`](src/Graphics/Components/Interactive/ButtonIconComponent.h)
- [`src/Graphics/Components/Interactive/ButtonIconComponent.cpp`](src/Graphics/Components/Interactive/ButtonIconComponent.cpp)
- [`src/Graphics/Components/General/HeaderComponent.h`](src/Graphics/Components/General/HeaderComponent.h)
- [`src/Graphics/Components/General/HeaderComponent.cpp`](src/Graphics/Components/General/HeaderComponent.cpp)
- [`src/Graphics/Components/Interactive/MenuDropdownComponent.h`](src/Graphics/Components/Interactive/MenuDropdownComponent.h)
- [`src/Graphics/Components/Interactive/MenuDropdownComponent.cpp`](src/Graphics/Components/Interactive/MenuDropdownComponent.cpp)
- [`src/PluginEditor.h`](src/PluginEditor.h)
- [`src/PluginEditor.cpp`](src/PluginEditor.cpp)
- [`src/Graphics/Configs/Units/PresetBrowserConfig.h`](src/Graphics/Configs/Units/PresetBrowserConfig.h)
- [`src/Graphics/Units/TuningComponent.h`](src/Graphics/Units/TuningComponent.h)
- [`src/Graphics/Units/TuningComponent.cpp`](src/Graphics/Units/TuningComponent.cpp)
