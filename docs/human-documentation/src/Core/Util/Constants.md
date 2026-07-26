# Constants.h

## Related docs
- Parent module doc: [`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md).
- [`docs/conventions.md`](docs/conventions.md) → the "global downscale step" entry, which `componentScaleSteps` backs.
- Its main consumers: [`docs/human-documentation/src/Core/Managers/GlobalScaleManager.md`](docs/human-documentation/src/Core/Managers/GlobalScaleManager.md), [`docs/human-documentation/src/Core/Managers/UserSettingsManager.md`](docs/human-documentation/src/Core/Managers/UserSettingsManager.md), [`docs/human-documentation/src/Core/Parameters/ParameterRegistry.md`](docs/human-documentation/src/Core/Parameters/ParameterRegistry.md), [`docs/human-documentation/src/Generators/OvertoneGenerator/OvertoneEngine.md`](docs/human-documentation/src/Generators/OvertoneGenerator/OvertoneEngine.md).
- Sibling constants file with the same origin date and the same open centralization question: [`docs/human-documentation/src/Core/Parameters/ParameterConfigs.md`](docs/human-documentation/src/Core/Parameters/ParameterConfigs.md).

## Role
A header-only namespace of project-wide `constexpr` values: the reference editor size and its bounds, the harmonic count, one drag-sensitivity value, and the downscale ladder.

## Design reasoning

**1300×700 is a *reference* size, not a fixed one — and almost everything else here is derived from it.** `minWidth`/`minHeight` are half of it and `maxWidth`/`maxHeight` double it, expressed as arithmetic on `width`/`height` rather than as independent literals, so changing the reference moves the whole envelope coherently. The reference is also the denominator [`GlobalScaleManager`](docs/human-documentation/src/Core/Managers/GlobalScaleManager.md) measures the editor against, and the default [`UserSettingsManager`](docs/human-documentation/src/Core/Managers/UserSettingsManager.md) opens at.

**`harmonicAmount = 512` is a locked decision with two stated grounds**: it **matches another plugin's convention** (Harmor uses 512), so users arrive already familiar with the range, and it covers most use cases. Note this constant is load-bearing well beyond the engine — it multiplies straight into the DAW-visible parameter count (512 volume + 512 phase = 1024 parameters registered by [`ParameterRegistry`](docs/human-documentation/src/Core/Parameters/ParameterRegistry.md)), so it is really a parameter-budget decision as much as a DSP one.

**`componentScaleSteps` is a downscale-only ladder, and the header explains at length why it must stay that way.** When a fixed-axis component does not fit, it steps down to the largest rung that does, rendered through a uniform `AffineTransform::scale()`. The header's own warning is the valuable part: **this is not the place for a future user-facing global zoom.** That would need a separate list with values above 1.0 which this ladder's steps apply on top of as a *base* scale — because auto-*upscaling* under an allotted-space rule is circular (flexible siblings would shrink in order to feed fixed ones). A rare case of a constant carrying the reasoning for what it must not become.

**`draggableTextLabelSensitivity` is the odd one out.** It is a single widget's tuning value sitting among project-wide constants, and it is normalized-value-per-pixel — which is why it is not one-size-fits-all across fields of different ranges (see History).

## History & evolution

**A gap-period file.** Its header dates it **2026-05-03**, but it first enters git at `d01275f` (2026-06-26) — created after the old repository's last commit and only tracked once the CMake repo began, the same story as [`docs/human-documentation/src/Core/Parameters/ParameterConfigs.md`](docs/human-documentation/src/Core/Parameters/ParameterConfigs.md).

**Its job at creation was de-duplication.** In the old repo the harmonic count was a raw `static const int harmonicAmount = 256` declared **twice, independently** — once in [`OvertoneComponent.h`](docs/human-documentation/src/Generators/OvertoneGenerator/OvertoneComponent.md) and once in [`OvertoneEngine.h`](docs/human-documentation/src/Generators/OvertoneGenerator/OvertoneEngine.md). Centralizing it here removed a genuine two-source-of-truth hazard.

**`harmonicAmount` went 256 → 512 in the gap period, and the reason is unusually well documented.** The original 256 rested on a **mistaken belief** — that 256 harmonics would cover the whole audible range when played at a low octave. That assumption survived from 2025-11 through the entire old-repo era untouched. It broke the first time it had to be defended: while **researching the status video**, the developer had to justify the number for the first time, found the **Harmor** precedent, and realized he needed to **double it**. So Harmor is the reference discovered while checking an undefended number, not the origin of the choice.

> Worth keeping as a general lesson, since it recurs: a long-held technical assumption survived eight months of development and was corrected the first time it had to be **explained to someone else**. _(A related note sometimes attached to this history — that the generator was "scoped at 64 harmonics with 512 as the target" — is **incorrect**: 64 was only ever implemented **for the video**, never used in actual development, and was never a step toward 512.)_

**`componentScaleSteps` arrived with the resizes work** (`f86ec7a`), and its meaning narrowed sharply afterwards. It was originally consumed by a **per-component local starvation check** as well as the global one; `62b413a` (2026-07-12) removed the local mechanism entirely after the two compounded multiplicatively, and since then the ladder has exactly one consumer — [`GlobalScaleManager`](docs/human-documentation/src/Core/Managers/GlobalScaleManager.md). The full arc is in that file's History.

**`draggableTextLabelSensitivity` was added with the tuning fields** (`00dbac6`, 2026-06-27), and later turned out to be at the centre of a real bug: the **octave** field's sensitivity was **25× smaller** than every other tuning field despite covering by far the narrowest range, requiring roughly 780px of drag per step. The correction is counter-intuitive and worth stating — sensitivity is normalized-value-per-pixel, so a **narrower** range needs a **larger** constant to keep per-step drag distance consistent, not a smaller one. The in-code comment describing it as "finer sensitivity" read as intentional, which is what made the bug easy to miss.

## Open questions / friction with Plugin-vision

- **This file is a named target of the Chapter 4 centralization pass**, alongside [`docs/human-documentation/src/Core/Parameters/ParameterConfigs.md`](docs/human-documentation/src/Core/Parameters/ParameterConfigs.md). The criterion for what earns a place here is a Chapter 4 question and is deliberately not guessed at.
- **`maxNotes` should be here and isn't.** [`docs/plugin-vision.md`](docs/plugin-vision.md) §7 states that the 32-voice ceiling **is a `Constants.h` value**; today it lives as `int maxNotes = 32` in [`PluginProcessor.h`](docs/human-documentation/src/PluginProcessor.md). That is drift against a locked decision, and §7 additionally requires voice count to be **user-selectable 1–32 with a default of 8**, where today 32 is both ceiling and fixed pool size.
- **`draggableTextLabelSensitivity` arguably belongs in a config, not here.** Every other widget-tuning value has been migrating into the config system; this one is a single component's drag feel sitting among genuinely global constants. It is also demonstrably *not* one value that suits all fields, per the octave bug above.
- **A user-facing global zoom is expected** and must not extend `componentScaleSteps` — see the header's own note and the Design reasoning above.
- ~~**`componentScaleSteps`' own header comment is stale.**~~ **Resolved 2026-07-26.** It had described the
  ladder as driven by "a component's fixed axis not fitting **its allotted space**" — the per-component local
  mechanism deleted at `62b413a`. The rungs were always correct; only the described trigger was wrong. The
  comment is now a `/** */` block stating the real trigger (the editor's overall size, via
  [`GlobalScaleManager`](docs/human-documentation/src/Core/Managers/GlobalScaleManager.md)), plus the
  ascending-order invariant the snap-down search depends on. The two related sites — the four stale
  `effectiveScaleStep()` references in `GlobalScaleManager.h` and the one in `PluginEditor.cpp` — were closed
  in the same pass.

## Reference

All members are `constexpr` in `namespace Constants`.

- `int width = 1300` / `int height = 700` — the reference editor size.
- `int minWidth = width / 2` / `int minHeight = height / 2` — lower resize bounds, derived.
- `int maxWidth = width * 2` / `int maxHeight = height * 2` — upper resize bounds, derived.
- `float draggableTextLabelSensitivity = 0.0005f` — normalized value per pixel of drag for [`TextLabelDraggableComponent`](docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md).
- `int harmonicAmount = 512` — partials per voice; also the multiplier on the registered parameter count.
- `std::array<float, 6> componentScaleSteps { 0.5f, 0.6f, 0.7f, 0.8f, 0.9f, 1.0f }` — the downscale-only ladder; **not** the place for a future global-zoom feature.

## Source files

**Documents this file:**
- [`src/Core/Util/Constants.h`](src/Core/Util/Constants.h) *(header-only namespace; no `.cpp`)*

**Related — source for files this doc refers to:**
- [`src/Core/Managers/GlobalScaleManager.h`](src/Core/Managers/GlobalScaleManager.h)
- [`src/Core/Managers/GlobalScaleManager.cpp`](src/Core/Managers/GlobalScaleManager.cpp)
- [`src/Generators/OvertoneGenerator/OvertoneComponent.h`](src/Generators/OvertoneGenerator/OvertoneComponent.h)
- [`src/Generators/OvertoneGenerator/OvertoneComponent.cpp`](src/Generators/OvertoneGenerator/OvertoneComponent.cpp)
- [`src/Generators/OvertoneGenerator/OvertoneEngine.h`](src/Generators/OvertoneGenerator/OvertoneEngine.h)
- [`src/Generators/OvertoneGenerator/OvertoneEngine.cpp`](src/Generators/OvertoneGenerator/OvertoneEngine.cpp)
- [`src/Core/Parameters/ParameterRegistry.h`](src/Core/Parameters/ParameterRegistry.h)
- [`src/Core/Parameters/ParameterRegistry.cpp`](src/Core/Parameters/ParameterRegistry.cpp)
- [`src/PluginProcessor.h`](src/PluginProcessor.h)
- [`src/PluginProcessor.cpp`](src/PluginProcessor.cpp)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.h`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.h)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp)
- [`src/Core/Managers/UserSettingsManager.h`](src/Core/Managers/UserSettingsManager.h)
- [`src/Core/Managers/UserSettingsManager.cpp`](src/Core/Managers/UserSettingsManager.cpp)
