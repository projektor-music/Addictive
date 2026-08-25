# TextLabelDraggableConfig

## Related docs
- [`docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md) — the component this styles; the missing Ctrl-modifier support and hover-feedback gaps live there, not here.
- [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md) — the key/`ConfigFactory` architecture this config is one instance of.
- [`docs/conventions.md`](docs/conventions.md) → "Standardized behavioral config fields" — this config's missing font-size field is tracked under the same convention as `ButtonTextConfig`/`ButtonIconConfig`.

## Role
Visual style data for [`TextLabelDraggableComponent`](docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md): background/outline/value-display colour roles, font typeface, decimal precision, and drag sensitivity. The bound `juce::RangedAudioParameter&` is never config data (per `conventions.md`, live `juce` references are always ctor args).

## Design reasoning

**Gained `textHeight` on 2026-07-26**, closing the same gap the button configs had. `TextLabelDraggableComponent::paint()` previously hardcoded `.withHeight(18.0f)` with no config field to read from. Authored at `18` — note this is the one config of the four whose value is not `14`, which is exactly why it needed a field of its own rather than a shared constant.

**`sensitivity` is correctly externalized**, and `decimalPlaces` was too until it left this config entirely on 2026-08-24 (see History) — same pattern as [`ButtonTextConfig`](docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md)'s outline geometry — reinforcing that the font-size omission is an isolated gap in this family of configs, not general under-configuration.

## History & evolution

**The draggable is the original; the static label was split out of it.** When [`TuningComponent`](docs/human-documentation/src/Graphics/Units/TuningComponent.md) was redesigned (`a7d2200`, 2026-07-01) it needed non-interactive descriptors, so [`TextLabelStaticConfig`](docs/human-documentation/src/Graphics/Configs/Components/TextLabelStaticConfig.md) was carved off — the `TextLabel` → `TextLabelStatic`/`TextLabelDraggable` split, the same single-functionality granularity principle as `Button` → `ButtonText`/`ButtonIcon` (see [`docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/ButtonTextConfig.md)'s History). `sensitivity` and `decimalPlaces` were the fields that made this the *draggable, value-bearing* half; `sensitivity` is now the only one of the pair left here.

**Was missing its font-size field until 2026-07-26**, the same gap as the button configs (`paint()` hardcoded `.withHeight(18.0f)`) — always tracked under `conventions.md`'s "Standardized behavioral config fields" rather than as an isolated oversight, and `sensitivity`/`decimalPlaces` being correctly externalized showed the omission was specific to font size.

**`decimalPlaces` left this config on 2026-08-24, and it is the one field here that was externalized to the wrong place.** The other fields describe how a label *looks*, which is genuinely per-key style. How many decimals a value prints is not a property of the label at all — it is a property of the parameter behind it, and the same parameter is displayed by the host's automation lane and (soon) a typed-entry popup, neither of which can see a config. So a count kept here was always a second copy free to disagree with what the DAW showed. It now lives on the parameter via [`docs/human-documentation/src/Core/Parameters/ParameterFormats.md`](docs/human-documentation/src/Core/Parameters/ParameterFormats.md), and the label asks the parameter. **Two alternatives lost:** adding a *unit* field here alongside `decimalPlaces` (the shape `docs/deferred.md` had recorded, which widens a shared config and every widget using it, and still leaves the host showing raw numbers), and formatting in the widget (no shared truth at all).

**The removal collapsed a key.** `TuningTextLabelDraggable_CoarsePitch` existed only to print two decimals where the general tuning key printed none — identical in every other field, same sensitivity — so with `decimalPlaces` gone the two were the same config and the variant was deleted. The [`AhdsrTextLabelDraggable`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrConfig.md) pair survived, because those two differ in `sensitivity`. Fixed in the four-config pass. The component's own missing Ctrl-fine drag support is a separate, component-level gap (see the component doc): Ctrl-drag = finer control is a plugin-wide interaction convention, and "finer control" need not even map to a parameter — so it belongs at a shared interactive-input layer, not re-invented per config.

## Reference

Every member of `TextLabelDraggableConfig`, one line each, grouped by role.

**Constructor**
- `TextLabelDraggableConfig(backgroundKey, outlineKey, valueDisplayKey, font, textHeight, outlineWidth, sensitivity, fixedWidth = std::nullopt, fixedHeight = std::nullopt, marginKey = std::nullopt)` — constructs the value object.

**Getters**
- `getBackgroundKey() const` — returns `backgroundKey`, a single-state `StateColorType` role.
- `getOutlineKey() const` — returns `outlineKey`, a single-state `StateColorType` role.
- `getValueDisplayKey() const` — returns `valueDisplayKey`, a single-state `StateColorType` role (no hover/select; matches the component having no hover feedback today).
- `getFont() const` — returns `font`, the value-text typeface.
- `getTextHeight() const` — returns `textHeight`, the value text's rendered pixel height; `18`.
- `getOutlineWidth() const` — returns `outlineWidth`, the field's border stroke width; `1.0f`. Added 2026-07-26 alongside the three other configs missing it.
- `getFixedWidth() const` — returns `fixedWidth` (`std::nullopt` means that axis flexes; unconsumed by any current call site).
- `getFixedHeight() const` — returns `fixedHeight`, same rule.
- `getSensitivity() const` — returns `sensitivity`; value change per pixel of vertical drag, correctly config-driven.

**Private members**
- `backgroundKey`, `outlineKey`, `valueDisplayKey` — single-state `StateColorType` roles.
- `font` — the value-text typeface.
- `textHeight` — the value text's rendered pixel height.
- `outlineWidth` — `float`; the field's border stroke width.
- `fixedWidth`, `fixedHeight` — the shared per-axis fixed-size fields (resizes plan §4.2).
- `sensitivity` — value change per pixel of vertical drag.

## Source files

**Documents this file:**
- [`src/Graphics/Configs/Components/TextLabelDraggableConfig.h`](src/Graphics/Configs/Components/TextLabelDraggableConfig.h)

**Related — source for files this doc refers to:**
- [`src/Graphics/Configs/Components/ButtonTextConfig.h`](src/Graphics/Configs/Components/ButtonTextConfig.h)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.h`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.h)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp)
- [`src/Graphics/Configs/Components/TextLabelStaticConfig.h`](src/Graphics/Configs/Components/TextLabelStaticConfig.h)
- [`src/Graphics/Units/TuningComponent.h`](src/Graphics/Units/TuningComponent.h)
- [`src/Graphics/Units/TuningComponent.cpp`](src/Graphics/Units/TuningComponent.cpp)
