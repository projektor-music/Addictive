# PresetBrowserComponent

## Related docs
- **Source**: [`src/Graphics/Units/PresetBrowserComponent.h`](../../../../../src/Graphics/Units/PresetBrowserComponent.h) / [`.cpp`](../../../../../src/Graphics/Units/PresetBrowserComponent.cpp).
- [`_module.md`](_module.md) — the unused `registry` field's connection to the newly-captured, undesigned randomization system.
- [`../Configs/Units/PresetBrowserConfig.md`](../Configs/Units/PresetBrowserConfig.md) — the purely compositional config this pairs with (no colours of its own).
- [`TuningComponent.md`](TuningComponent.md) — the sibling Unit with a mandatory, immediately-consumed registry reference — the contrasting case to this file's unused optional one.
- [`docs/overviews/2026-07-04_future-architecture-snapshot.md`](../../../../overviews/2026-07-04_future-architecture-snapshot.md) — `IconManager`; this file hardcodes its own back/forward/menu icon glyphs as raw Phosphor codepoints.

## Role
A back/forward/menu icon-button cluster plus a preset-name dropdown, composed from `ButtonIconComponent` and `MenuDropdownComponent` — the header-hosted (or standalone) preset browser widget.

## Design reasoning

**`registry` is unused speculative groundwork — flagged for removal, not fixed here.** The constructor accepts `ParameterRegistry* registry = nullptr`, stored on the component but never read anywhere. Investigating this surfaced that it was placeholder groundwork for an undesigned future randomization system (see `_module.md` and the new "Randomization (OPEN)" section added to `docs/plugin-vision.md` §7 during this documentation session). **This is tracked as an issue to act on in a future code session, not changed here**: delete the field/parameter now, re-add once randomization is actually designed and it's clear what shape the dependency should take.

**`paint()` is empty — matches `PresetBrowserConfig` holding no colours of its own.** This Unit draws nothing itself; its entire visual identity comes from its composed children.

## Reference

Every member of `PresetBrowserComponent`, one line each:

- `PresetBrowserComponent(ConfigKeys::PresetType type, ParameterRegistry* registry = nullptr)` — see Design reasoning re: `registry`; builds back/forward/menu `ButtonIconComponent`s and the preset `MenuDropdownComponent`.
- `~PresetBrowserComponent() override` — empty; default member teardown.
- `std::function<void()> onBack`, `onForward`, `onMenu` — forwarded from the composed `ButtonIconComponent`s' `onClick`.
- `std::function<void(int)> onPresetSelected` — forwarded from the composed `MenuDropdownComponent`'s `onSelect`.
- `void paint(juce::Graphics&) override` — empty; this Unit draws nothing itself (see Design reasoning).
- `void resized() override` — lays out back/forward on the left, menu on the right, the preset dropdown filling the remaining space.
- `const PresetBrowserConfig& config` *(private)* — resolved style data.
- `ParameterRegistry* registry` *(private)* — may be null; unused beyond storage today, see Design reasoning.
- `std::unique_ptr<ButtonIconComponent> backButton`, `forwardButton`, `menuButton` *(private)* — the three icon buttons; back/forward/menu glyphs (`0xE138`, `0xE13A`, `0xE2F0`) are hardcoded Phosphor codepoint literals at construction — the `IconManager` candidate fix applies here too.
- `std::unique_ptr<MenuDropdownComponent> presetDropdown` *(private)* — the preset-name dropdown.
