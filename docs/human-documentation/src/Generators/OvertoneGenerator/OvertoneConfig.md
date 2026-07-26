# OvertoneConfig

## Related docs
- The component this configures: [`docs/human-documentation/src/Generators/OvertoneGenerator/OvertoneComponent.md`](docs/human-documentation/src/Generators/OvertoneGenerator/OvertoneComponent.md).
- The base class whose config it holds a key to: [`docs/human-documentation/src/Graphics/Configs/Components/PanelConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/PanelConfig.md), [`docs/human-documentation/src/Graphics/Components/General/PanelComponent.md`](docs/human-documentation/src/Graphics/Components/General/PanelComponent.md).
- The sibling config that lives outside `Graphics/` for the same reason: [`docs/human-documentation/src/Generators/OvertoneGenerator/Units/HarmonicEditorConfig.md`](docs/human-documentation/src/Generators/OvertoneGenerator/Units/HarmonicEditorConfig.md).
- The child-key pattern it follows: [`docs/human-documentation/src/Graphics/Configs/Units/TuningConfig.md`](docs/human-documentation/src/Graphics/Configs/Units/TuningConfig.md), [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md).
- [`docs/conventions.md`](docs/conventions.md) → "Component and config architecture" (the awarding rule and the child-key rule).

## Role
Layout data for [`OvertoneComponent`](docs/human-documentation/src/Generators/OvertoneGenerator/OvertoneComponent.md): the key of the panel it is drawn as, and how its content area splits vertically.

## Design reasoning

**It holds the panel key as a child key, so the component takes one key instead of two.** `OvertoneComponent` derives [`PanelComponent`](docs/human-documentation/src/Graphics/Components/General/PanelComponent.md), so it needs a `PanelConfig` *as well as* its own — the component passes `config.getPanelKey()` straight up to its base. **Rejected alternative: two constructor arguments** (`OvertoneComponent(overtoneKey, panelKey, registry)`), which is more direct but breaks the project-wide "one key plus per-instance content" construction shape and pushes a decision onto every call site that belongs in the config.

**This is the child-key pattern applied to a *base class* rather than to composed children, which is new.** [`TuningConfig`](docs/human-documentation/src/Graphics/Configs/Units/TuningConfig.md) holds four keys for widgets its component *builds*; this holds one key for the config its component *inherits*. The mechanism is identical and `ConfigKeys.h` already exists specifically so configs can hold child keys without a circular include against `ConfigFactory` — but the direction is worth naming, because "child key" reads as composition and here it is inheritance.

**A config was awarded because it is a generator's main surface.** Settled 2026-07-26 alongside the rule itself: `OvertoneComponent`'s interior proportions are exactly the kind of thing live editing is for. Contrast [`TuningPanelComponent`](docs/human-documentation/src/Generators/OvertoneGenerator/TuningPanelComponent.md), which gets **no** config — a structural util panel whose whole job is grouping two real unit components.

**Growing `PanelConfig` instead was never taken up.** Adding a `topRow` field there would attach this one generator's proportions to `WaveformDisplayPanel`, `OutputSectionPanel`, `MainPanel` and every other panel in the plugin. The coverage audit that found the orphaned value listed this explicitly as the option to avoid.

**No colour fields and no fixed size.** The component paints nothing beyond what `PanelComponent` draws, and its per-axis size comes from the `PanelConfig` that `panelKey` resolves — so duplicating `fixedWidth`/`fixedHeight` here would create a second, competing source of truth for the same question.

**The split is stored as a numerator/denominator pair, not as one float ratio, and that is deliberate.** `resized()` computes `(height / denominator) * numerator` — divide first, then multiply. That is **not** the same as `height * 3 / 5` or `height * 0.6f` under integer truncation: the three disagree by up to a pixel at most heights. The divide-then-multiply form is what the layout was originally authored and eyeballed against, so it is preserved exactly rather than "cleaned up" into a ratio. **This mattered more than usual because `OvertoneComponent` has no screenshot baseline** — nothing would have caught a one-pixel drift. Whether the truncation is worth keeping is a real question, just not one a relocation should have answered silently.

## History & evolution

**Created 2026-07-26, closing the config-coverage audit's second finding.** The audit that gave `HarmonicEditor` its config found `OvertoneComponent` in a third state neither "has a config" nor "has none": it *passed* a "does it resolve a config?" check, because it takes a `ConfigKeys::PanelType` and gets a `PanelConfig` by inheriting `PanelComponent` — but that is the *panel's* config, describing the frame it draws as a panel, with nowhere to put its own interior values. `resized()`'s `(bounds.getHeight() / 5) * 3` was the orphaned value that exposed it, and it became this config's first real field.

**The shape was left unruled for a week, deliberately.** When the awarding rule was settled (2026-07-26) it decided *that* `OvertoneComponent` gets a config but not *what shape*, precisely because the two-configs question needed its own answer. The developer's ruling closed it: the child key, "which I believe is the standard throughout the project" — and it is.

## Reference

Every member of `OvertoneConfig`, one line each:

- `OvertoneConfig(panelKey, topRowNumerator, topRowDenominator)` — constructs the value object.
- `getPanelKey() const` — returns `panelKey`, the `ConfigKeys::PanelType` passed up to `PanelComponent`; `OscillatorPanel`.
- `getTopRowNumerator() const` — returns `topRowNumerator`; `3`. How many of `topRowDenominator` vertical divisions the editor row takes.
- `getTopRowDenominator() const` — returns `topRowDenominator`; `5`. Total vertical divisions the content area is split into.
- `panelKey` *(private)* — the base class's config key.
- `topRowNumerator`, `topRowDenominator` *(private)* — `int`s, kept as a pair so the integer division is reproducible (see Design reasoning).

## Source files

**Documents this file:**
- [`src/Generators/OvertoneGenerator/OvertoneConfig.h`](src/Generators/OvertoneGenerator/OvertoneConfig.h)

**Related — source for files this doc refers to:**
- [`src/Generators/OvertoneGenerator/OvertoneComponent.h`](src/Generators/OvertoneGenerator/OvertoneComponent.h)
- [`src/Generators/OvertoneGenerator/OvertoneComponent.cpp`](src/Generators/OvertoneGenerator/OvertoneComponent.cpp)
- [`src/Generators/OvertoneGenerator/TuningPanelComponent.h`](src/Generators/OvertoneGenerator/TuningPanelComponent.h)
- [`src/Graphics/Components/General/PanelComponent.h`](src/Graphics/Components/General/PanelComponent.h)
- [`src/Graphics/Configs/Components/PanelConfig.h`](src/Graphics/Configs/Components/PanelConfig.h)
- [`src/Graphics/Configs/Units/TuningConfig.h`](src/Graphics/Configs/Units/TuningConfig.h)
- [`src/Graphics/Configs/ConfigKeys.h`](src/Graphics/Configs/ConfigKeys.h)
- [`src/Graphics/Configs/ConfigFactory.h`](src/Graphics/Configs/ConfigFactory.h)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)
- [`src/Tests/UnitTests/ConfigFactoryTests.cpp`](src/Tests/UnitTests/ConfigFactoryTests.cpp)
