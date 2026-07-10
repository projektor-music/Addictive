# PresetBrowserComponent

## Related docs
- **Source**: [`src/Graphics/Units/PresetBrowserComponent.h`](../../../../../src/Graphics/Units/PresetBrowserComponent.h) / [`.cpp`](../../../../../src/Graphics/Units/PresetBrowserComponent.cpp).
- [`_module.md`](_module.md) — the now-removed `registry` field's connection to the newly-captured, undesigned randomization system.
- [`../Configs/Units/PresetBrowserConfig.md`](../Configs/Units/PresetBrowserConfig.md) — the purely compositional config this pairs with (no colours of its own).
- [`TuningComponent.md`](TuningComponent.md) — the sibling Unit with a mandatory, immediately-consumed registry reference — the contrasting case this file's removed, never-consumed one used to be.
- [`docs/overviews/2026-07-04_future-architecture-snapshot.md`](../../../../overviews/2026-07-04_future-architecture-snapshot.md) — `IconManager`; this file hardcodes its own back/forward/menu icon glyphs as raw Phosphor codepoints.

## Role
A back/forward/menu icon-button cluster plus a preset-name dropdown, composed from `ButtonIconComponent` and `MenuDropdownComponent` — the header-hosted (or standalone) preset browser widget.

## Design reasoning

**`registry` was unused speculative groundwork — removed 2026-07-04.** The constructor used to accept `ParameterRegistry* registry = nullptr`, stored on the component but never read anywhere. Investigating this surfaced that it was placeholder groundwork for an undesigned future randomization system (see `_module.md` and the "Randomization (OPEN)" section in `docs/plugin-vision.md` §7). Per `docs/plans/2026-07-04_state-color-config-refactor.md` Phase 3.1, the field/parameter was deleted rather than left as unconsumed groundwork; it will be re-added once randomization is actually designed and it's clear what shape the dependency should take.

**`paint()` is empty — matches `PresetBrowserConfig` holding no colours of its own.** This Unit draws nothing itself; its entire visual identity comes from its composed children.

**Derives `BaseComponent` directly (2026-07-09, resizes plan Chapter 1) — there is deliberately no `BaseUnit` intermediate.** Same migration as `TuningComponent`'s, same reasoning (see `TuningComponent.md`): the shared fixed-size contract, two one-line forwards to `PresetBrowserConfig`'s `fixedWidth`/`fixedHeight` fields (`std::optional<int>` since resizes plan §4.2; `isResizable()` is derived from these, non-virtual, not forwarded), and `applyFixedSizeFromConfig()` at the end of the constructor. Its two real host call sites (`PluginEditor`'s tab row, `HeaderComponent`'s header row) still do their own hand-written `getFixedWidth()` reads (now dereferencing the optional, since both are always set) rather than a `layoutRow()` call — retrofitting them is the resizes plan's explicitly optional stretch scope, not part of the migration.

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
