# Constants.h

## Related docs
- Parent module doc: [`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md).
- [`docs/conventions.md`](docs/conventions.md) → the "global downscale step" entry, which `componentScaleSteps` backs.
- Its main consumers: [`docs/human-documentation/src/Core/Managers/GlobalScaleManager.md`](docs/human-documentation/src/Core/Managers/GlobalScaleManager.md), [`docs/human-documentation/src/Core/Managers/UserSettingsManager.md`](docs/human-documentation/src/Core/Managers/UserSettingsManager.md), [`docs/human-documentation/src/Core/Parameters/ParameterRegistry.md`](docs/human-documentation/src/Core/Parameters/ParameterRegistry.md), [`docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md).
- Sibling constants file with the same origin date and the same open centralization question: [`docs/human-documentation/src/Core/Parameters/ParameterConfigs.md`](docs/human-documentation/src/Core/Parameters/ParameterConfigs.md).
- What the analysis ceiling sizes: [`docs/human-documentation/src/Core/Analysis/AudioTap.md`](docs/human-documentation/src/Core/Analysis/AudioTap.md).

## Role
A header-only class -- a named scope with a deleted constructor, never instantiated -- of project-wide `constexpr` values: the reference editor size and its bounds, the harmonic count, one drag-sensitivity value, the downscale ladder, and the analysis tap's capacity ceiling.

## Design reasoning

**1300×700 is a *reference* size, not a fixed one — and almost everything else here is derived from it.** `minWidth` is half of it and `maxWidth`/`maxHeight` double it, expressed as arithmetic on `width`/`height` rather than as independent literals, so changing the reference moves the whole envelope coherently. (`minHeight` was `height / 2` too until 2026-08-23 — see below.) The reference is also the denominator [`GlobalScaleManager`](docs/human-documentation/src/Core/Managers/GlobalScaleManager.md) measures the editor against, and the default [`UserSettingsManager`](docs/human-documentation/src/Core/Managers/UserSettingsManager.md) opens at.

**`harmonicAmount = 512` is a locked decision with two stated grounds**: it **matches another plugin's convention** (Harmor uses 512), so users arrive already familiar with the range, and it covers most use cases. Note this constant is load-bearing well beyond the engine — it multiplies straight into the DAW-visible parameter count (512 volume + 512 phase = 1024 parameters registered by [`ParameterRegistry`](docs/human-documentation/src/Core/Parameters/ParameterRegistry.md)), so it is really a parameter-budget decision as much as a DSP one.

**`componentScaleSteps` is a downscale-only ladder, and the header explains at length why it must stay that way.** When a fixed-axis component does not fit, it steps down to the largest rung that does, rendered through a uniform `AffineTransform::scale()`. The header's own warning is the valuable part: **this is not the place for a future user-facing global zoom.** That would need a separate list with values above 1.0 which this ladder's steps apply on top of as a *base* scale — because auto-*upscaling* under an allotted-space rule is circular (flexible siblings would shrink in order to feed fixed ones). A rare case of a constant carrying the reasoning for what it must not become.

**The file gained a stated admission criterion 2026-07-26**, because until then it had none and had accumulated a counter-example. The header now says widget-level tuning values do not belong here — those live on a component's own config, where they can differ per instance and become live-editable — and that this file is for facts that are the same everywhere. That rule is what removed `draggableTextLabelSensitivity` (see History) and what admitted the editor-chrome constants.

**The editor's tab row is here rather than on a config, and that is a deliberate exception.** `headerHeight`/`tabButtonWidth`/`tabButtonGap` are layout values, which everywhere else in this codebase means "config field". They are here because [`PluginEditor`](docs/human-documentation/src/PluginEditor.md) is not a `BaseComponent` and resolves no config, so there is nothing to put them on; centralizing them was the available fix for five duplicated `28`s, four `80`s and three `2`s. **Revisit if the editor ever gains a config** — the values would be better there.

**`headerHeight` carries an invariant the constant itself enforces.** It is both the tab row's height and the Y at which all four tab panels start. Those were two separate literals before, free to drift into an overlap or a gap; one constant makes that impossible.

**`maxVoices` is a CPU bound, not a parameter-budget one.** `plugin-vision.md` §7 is explicit that parameters are per-slot rather than per-voice, so raising the voice ceiling does not consume the host's parameter budget the way `harmonicAmount` does. That is why it is freely tunable while `harmonicAmount` is a locked decision.

**The analysis constants are a *ceiling shared between systems*, which is why they are here rather than on a view's config.** `analysisMaxWindowMilliseconds`, `analysisTriggerHeadroomMilliseconds` and `analysisMaxSampleRate` size the ring [`AudioTap`](docs/human-documentation/src/Core/Analysis/AudioTap.md) allocates, and that ring is allocated **once and never resized** — so the number cannot be derived per session, and it has to be agreed on by the producer that allocates it and by every view that later asks for a window.

That is exactly the admission criterion above: a fact that is the same everywhere. **The millisecond options a view actually offers are still that view's own config** — this file holds only the ceiling those options must stay at or under. Raising an option past it silently shortens the trigger's backwards search rather than failing, which is the kind of coupling that has to be written down rather than remembered.

**The three numbers were reasoned about in this order**, and the reasoning is the point of them being three rather than one:
- **50 ms of window** — one cycle of a 20 Hz fundamental, so "a full cycle of the lowest note anyone can hear". Past that a longer window stops showing a waveform and starts showing a block of colour.
- **50 ms of trigger headroom** — a triggered trace searches *backwards* from the newest sample that could start a full window, so it needs history older than what it draws. Worst case that search covers one whole period of the lowest frequency, which is the same 50 ms.
- **192 kHz** — the highest rate in common use. A host running faster still works: the ring holds proportionally less time, degrading the longest window rather than breaking.

**`analysisTapCapacitySamples` is derived, and a `static_assert` holds it to that.** It is the same arrangement `minHeight` uses — declared after the values it is made of — but with a guard the layout constants do not have, because the failure is quieter: a capacity that no longer covered its durations would not crash, it would draw a shorter trace than the menu promised. The assertion fails the build if the `int` cast ever truncates the duration away, or if someone replaces the expression with a literal that then goes stale. It is strict on purpose: a fractional total duration fails rather than rounding down, which is the "round up generously" instruction made mechanical.

**`semitonesPerOctave`/`centsPerSemitone` exist for a system that is not built yet.** Two values used in one expression would not normally earn constants, and the pitch math would read fine with `12` in it. They are named because §8 locks a **12-TET Global Scale** as a cross-cutting system, so the assumption is going to be read from more places than the one it has today — and a named constant is where that assumption becomes findable.

**`ahdsrCardOffsetY` became `modulatorCardBottomGap` and `modulatorRackBottomGap` (2026-09-22).** One
gap measured downward from the assignment bar could not express what the dock actually looks like:
the cards and the rack are spaced off the dock's *bottom*, by different amounts, and a single
top-anchored offset made both depend on the card's height. Two bottom gaps state the two distances
directly, and the dock's stack — content top, assign bar, card, bottom gap — then sums to
`modulatorPanelHeight` exactly.

**`modulationDragPixels` is 200 and is no longer a fallback (2026-09-22).** It was 150 and applied
only to a toggle button, since a knob and a value field each answered the modulation mixin with their
own value sensitivity. It is now the distance on *every* control, authored at 200 because that is the
octave field's own sweep and the developer approved that by feel.

### `rackCardOffsetX` became `modulatorRackInset`

The old constant was one axis only: the LFO card sat 8px from the rack's left and flush against its
top, which put its top edge above the envelope card's and its bottom edge below. The rename is not
cosmetic — the number is now used on three sides, and the rack itself starts one inset *above* the
anchor card's top so there is room to take it.

**The rack's right edge is deliberately not this inset.** It is the space the next modulator card
will be tiled into, not a margin, and giving it the same number would make a future second card look
like it was inset when it was simply not there yet.

The rack's bottom gap (`modulatorRackBottomGap`, 5) equals this inset, and that equality is what
lands the two cards' bottom edges level. `EditorLayoutTests` asserts it, because it is an agreement
between two constants that nothing else would report breaking.

## History & evolution

**Converted from a namespace to a class, 2026-09-05.** Part of the seven-scope normalization that opened the musical-scale work; see [`docs/conventions.md`](docs/conventions.md) -> "A scope holding shared functions or shared constants is a class with a deleted constructor". No call site, no behaviour and no rendered pixel changed -- `X::y` reads identically either way -- so the whole conversion touched only the declaring file. The point of the rule is that the deleted constructor states the intent a namespace leaves unsaid: this type is a named scope, never an object.

**A gap-period file.** Its header dates it **2026-05-03**, but it first enters git at `d01275f` (2026-06-26) — created after the old repository's last commit and only tracked once the CMake repo began, the same story as [`docs/human-documentation/src/Core/Parameters/ParameterConfigs.md`](docs/human-documentation/src/Core/Parameters/ParameterConfigs.md).

**Its job at creation was de-duplication.** In the old repo the harmonic count was a raw `static const int harmonicAmount = 256` declared **twice, independently** — once in [`OvertoneComponent.h`](docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md) and once in [`OvertoneEngine.h`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md). Centralizing it here removed a genuine two-source-of-truth hazard.

**`harmonicAmount` went 256 → 512 in the gap period, and the reason is unusually well documented.** The original 256 rested on a **mistaken belief** — that 256 harmonics would cover the whole audible range when played at a low octave. That assumption survived from 2025-11 through the entire old-repo era untouched. It broke the first time it had to be defended: while **researching the status video**, the developer had to justify the number for the first time, found the **Harmor** precedent, and realized he needed to **double it**. So Harmor is the reference discovered while checking an undefended number, not the origin of the choice.

> Worth keeping as a general lesson, since it recurs: a long-held technical assumption survived eight months of development and was corrected the first time it had to be **explained to someone else**. _(A related note sometimes attached to this history — that the generator was "scoped at 64 harmonics with 512 as the target" — is **incorrect**: 64 was only ever implemented **for the video**, never used in actual development, and was never a step toward 512.)_

**`componentScaleSteps` arrived with the resizes work** (`f86ec7a`), and its meaning narrowed sharply afterwards. It was originally consumed by a **per-component local starvation check** as well as the global one; `62b413a` (2026-07-12) removed the local mechanism entirely after the two compounded multiplicatively, and since then the ladder has exactly one consumer — [`GlobalScaleManager`](docs/human-documentation/src/Core/Managers/GlobalScaleManager.md). The full arc is in that file's History.

**`draggableTextLabelSensitivity` was added with the tuning fields** (`00dbac6`, 2026-06-27), and later turned out to be at the centre of a real bug: the **octave** field's sensitivity was **25× smaller** than every other tuning field despite covering by far the narrowest range, requiring roughly 780px of drag per step. The correction is counter-intuitive and worth stating — sensitivity is normalized-value-per-pixel, so a **narrower** range needs a **larger** constant to keep per-step drag distance consistent, not a smaller one. The in-code comment describing it as "finer sensitivity" read as intentional, which is what made the bug easy to miss.

**`minHeight` stopped being half the reference on 2026-08-23, and the reason is worth knowing.** The modulator dock gained a fixed height (`modulatorPanelHeight`), which makes it and the tab row both incompressible — so whatever the window's minimum height is, the tab area is exactly `minHeight − headerHeight − modulatorPanelHeight`, and that has to still be worth showing. `minHeight` is therefore now **derived from its own parts** rather than from the reference size: `headerHeight + modulatorPanelHeight + minTabAreaHeight`. It rose 350 → 528 as a direct consequence, which is a real cost accepted for the dock never having to negotiate with the cards inside it.

The alternative — leaving `minHeight` authored and remembering to raise it whenever the dock's height changed — is exactly the drift this file's derived-not-literal style exists to prevent. It also placed the constant physically lower in the file, after the three values it is made of, since a `constexpr` cannot use a name declared below it.

**`modulatorDividerPercentage` was deleted 2026-08-23, a second instance of the dead-constant pattern below.** Once the dock's height was fixed, the percentage had no reader — and the code that had been reading it was *wrong*: it computed one number as a height (`bounds.getHeight() × 0.6`) and then used it as the modulator panel's absolute Y without adding `headerHeight`, overlapping the two panels by 26 px and leaving a 30 px dead strip at the bottom of the editor. Deleting it rather than leaving it unread follows the same rule the sensitivity constant established.

**And it was deleted 2026-07-26, having become dead without anyone noticing.** The bug above is exactly what killed it: the fix was per-field sensitivity, which meant a config field (`TextLabelDraggableConfig::getSensitivity()`), which left the constant with **zero readers** while every other entry in the file had 2–24. Nothing surfaces a dead `constexpr` — it compiles, it reads as intentional, and its own doc entry above argued it was *misplaced* rather than *unused*. It was found by counting readers per constant during the Chapter 4 audit, not by reading the file. **General lesson: when a value migrates into the config system, the migration is not finished until the original is deleted** — and a centralization pass should count readers, because "is this value in the right place" and "is anything still reading it" are different questions and only the first one is obvious.

**The analysis ceiling arrived 2026-08-29** with the audio→UI tap, and it is the first entry here owned by a system with no user-facing surface yet — both measured views that will read it are unbuilt. It is in this file rather than deferred to them because the producer that allocates the ring needs the number *before* any view exists to ask for a window.

## Open questions / friction with Plugin-vision

- ~~**This file is a named target of the Chapter 4 centralization pass.**~~ **Resolved 2026-07-26.** The admission criterion is now stated in the header and in Design reasoning above: facts that are the same everywhere, not widget-level tuning values.
- ~~**`maxNotes` should be here and isn't.**~~ **Resolved 2026-07-26** — it is now `Constants::maxVoices`, renamed to match [`docs/plugin-vision.md`](docs/plugin-vision.md)'s own vocabulary. **One half of the drift remains open:** §7 requires voice count to be **user-selectable 1–32**, and today `maxVoices` is still both the ceiling *and* the fixed pool size, with no user setting. The constant is now in the right place for that to be built on; nothing else changed about the behaviour.
- ~~**`draggableTextLabelSensitivity` arguably belongs in a config, not here.**~~ **Resolved 2026-07-26** — it had already moved to `TextLabelDraggableConfig` and the constant was dead. Deleted. See History.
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

All members are `static constexpr` data members of `class Constants`, whose constructor is deleted.

- `int width = 1300` / `int height = 700` — the reference editor size.
- `int minWidth = width / 2` — lower resize bound on the horizontal axis, derived from the reference.
- `int maxWidth = width * 2` / `int maxHeight = height * 2` — upper resize bounds, derived.
- `int headerHeight = 28` — tab row height, and the Y at which every tab panel starts.
- `int tabButtonWidth = 80` / `int tabButtonGap = 2` — one tab button, and the space between two.
- `int modulatorPanelHeight = 300` — the modulator dock's height at **every** editor size; it does not flex.
- `int modulatorAssignBarHeight = 26` — the strip across the dock's top holding the modulation assign bar; 26 since 2026-10-24, when the developer traded 2px of it and 5px of the cards for a gap.
- `int modulatorAssignBarGap = 2` — the gap the developer asked for between the assign bar and the modulator rack, so the bar no longer touches the card area.
- `int minTabAreaHeight = 200` — the shortest the tab area may become, which is what sets `minHeight`.
- `int minHeight = headerHeight + modulatorPanelHeight + minTabAreaHeight` — lower resize bound on the vertical axis. Derived from its parts rather than from the reference size, and declared after them for that reason.
- `int harmonicAmount = 512` — partials per voice; also the multiplier on the registered parameter count.
- `int maxVoices = 32` — polyphony ceiling and the engine's fixed pool size.
- `double semitonesPerOctave = 12.0` / `double centsPerSemitone = 100.0` — the 12-TET conversion facts.
- `double analysisMaxWindowMilliseconds = 50.0` — the longest window a measured view may draw. A **shared ceiling, not a menu**: a view's own options live on its config and must stay at or under this.
- `double analysisTriggerHeadroomMilliseconds = 50.0` — history kept *older* than the drawn window, for a trigger to search backwards through.
- `double analysisMaxSampleRate = 192000.0` — the rate the ring is sized for. A faster host degrades the longest window rather than breaking.
- `int analysisTapCapacitySamples` — derived from the three above; the per-channel ring length `AudioTap` allocates. Guarded by a `static_assert` that it still covers the durations it is named after.
- `std::array<float, 6> componentScaleSteps { 0.5f, 0.6f, 0.7f, 0.8f, 0.9f, 1.0f }` — the downscale-only ladder; **not** the place for a future global-zoom feature.

## Source files

**Documents this file:**
- [`src/Core/Util/Constants.h`](src/Core/Util/Constants.h) *(header-only class; no `.cpp`)*

**Related — source for files this doc refers to:**
- [`src/Core/Managers/GlobalScaleManager.h`](src/Core/Managers/GlobalScaleManager.h)
- [`src/Core/Managers/GlobalScaleManager.cpp`](src/Core/Managers/GlobalScaleManager.cpp)
- [`src/Generate/Overtone/OvertoneComponent.h`](src/Generate/Overtone/OvertoneComponent.h)
- [`src/Generate/Overtone/OvertoneComponent.cpp`](src/Generate/Overtone/OvertoneComponent.cpp)
- [`src/Generate/Overtone/OvertoneEngine.h`](src/Generate/Overtone/OvertoneEngine.h)
- [`src/Generate/Overtone/OvertoneEngine.cpp`](src/Generate/Overtone/OvertoneEngine.cpp)
- [`src/Core/Parameters/ParameterRegistry.h`](src/Core/Parameters/ParameterRegistry.h)
- [`src/Core/Parameters/ParameterRegistry.cpp`](src/Core/Parameters/ParameterRegistry.cpp)
- [`src/PluginProcessor.h`](src/PluginProcessor.h)
- [`src/PluginProcessor.cpp`](src/PluginProcessor.cpp)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.h`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.h)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp)
- [`src/Core/Managers/UserSettingsManager.h`](src/Core/Managers/UserSettingsManager.h)
- [`src/Core/Managers/UserSettingsManager.cpp`](src/Core/Managers/UserSettingsManager.cpp)

## Keyboard navigation (2026-10-04)

- `navigationKeyStepPixels` is 2, the drag pixels one arrow press stands for on every control, and the four ring constants size the navigation ring.
