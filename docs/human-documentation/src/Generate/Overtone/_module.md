# Overtone — module doc

## Related docs
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §5 "Oscillator Types" — why additive leads, and what the other types will be.
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §3 "Signal Chain" and §4.1 "OSC Tab" — the eight-lane model this folder is destined to become *content* for.
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §7 "Voice Model" — the polyphony/envelope design this folder's engine only partly implements.
- [`docs/conventions.md`](docs/conventions.md) — component/config architecture; the block/child layout contract described below.
- Sibling module docs: [`docs/human-documentation/src/Graphics/_module.md`](docs/human-documentation/src/Graphics/_module.md) (the widget library everything here is built from), [`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md) (parameters, constants, serialization).

## Role
**The additive generator — one oscillator type among several**, comprising its DSP engine and the whole interface for editing a harmonic series.

## Design reasoning

**This folder is the *swappable content*, not the lane.** That distinction matters for reading everything in it. [`docs/plugin-vision.md`](docs/plugin-vision.md) §3/§4.1 describe eight oscillator lanes, each hosting a swappable type (Overtone / Wavetable / Basic). `OvertoneGenerator` **is** the oscillator that gets swapped in — not the compartment holding it. The lane system is **deferred to V1**; the demo ships a single fixed-architecture oscillator.

> **So today's code fuses two levels, and that is transitional rather than intended.** [`OvertoneComponent`](docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md) currently owns both type-specific content ([`HarmonicEditor`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md)) and things §5 calls **shared lane components** ([`TuningPanelComponent`](docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md) and [`OutputSectionComponent`](docs/human-documentation/src/Graphics/Units/OutputSectionComponent.md)). Read any lane-level responsibility here as "not yet moved," not as settled ownership. A dedicated lanes area is expected inside the future `Generate/` folder, owning swapping, moving, and the panel oscillators are dropped into.

**A container positions blocks; each block positions its own children.** This is the folder's organizing layout principle and it has a concrete origin (see History): [`OvertoneComponent`](docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md) decides *where the blocks go* and nothing more, while each block — the tuning panel, the harmonic editor — lays out its own interior. It is why [`TuningPanelComponent`](docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md) exists as a wrapper at all, and it predates and motivated `BaseComponent::layoutRow()`, which is the generalized form of the same idea.

**A block that can show more than one thing splits into a host and a folder of views (2026-08-29).** [`WaveformDisplayComponent`](docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md) keeps the panel, the padding and the menu; [`Units/Views/`](docs/human-documentation/src/Generate/Overtone/Units/Views/_module.md) holds one class per picture, behind one abstract base the host owns the current one as. It is the block/child contract above applied one level further down — a host positions its view and nothing more — and it was done **before** the second view existed, so the two measured views arrive as drop-ins rather than as another refactor.

**A Unit lives with its owner when only its owner can use it.** [`HarmonicEditor`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md) is a composite built from Graphics components, exactly like [`TuningComponent`](docs/human-documentation/src/Graphics/Units/TuningComponent.md) and [`PresetBrowserComponent`](docs/human-documentation/src/Graphics/Units/PresetBrowserComponent.md) — but those live in `src/Graphics/Units/` and this one does not. The rule the developer confirmed: **`Graphics/` holds what is reusable across the plugin; a feature folder holds its own `Units/` for composites only that feature can use.** A harmonic editor is meaningless outside an additive generator, so it stays here.

**The engine talks to parameters, never to the interface.** [`OvertoneEngine`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md) reads through [`ParameterRegistry`](docs/human-documentation/src/Core/Parameters/ParameterRegistry.md); [`HarmonicEditor`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md) writes through it. Neither knows the other exists. This is the 2025 modular-design rule — the Editor talks only to the APVTS — and it is what lets the engine be tested headlessly and the editor be re-skinned independently.

**Additive is the flagship and was built first on purpose.** It is the most demanding type, so it proves the parameter, modulation, and UI foundations early; it is also the origin of the plugin's whole compartmentalization principle, since realizing additive *could not* carry the entire signal chain on one surface is what produced the staged design.

## History & evolution

**The generator and the tab system arrive in the same commit** — `0b13e01` (2025-11-02, "Added Tab system & started additive generator") in the old repository. `OvertoneComponent` and [`OvertoneEngine`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md) all carry a `Created: 1 Nov 2025 4:22pm` stamp, minutes apart: the interface and the DSP were conceived as a pair from the start, not one retrofitted onto the other. The folder moved to `src/Generators/` unchanged at the CMake migration (`d01275f`, 2026-06-26).

**It became `src/Generate/Overtone/` on 2026-08-08, adopting the flat per-tab section layout (SEP8).** The old `Generators/OvertoneGenerator/` nesting named the same thing twice and had no room for the *other* two sections; the new shape is one folder per tab (`Generate/`, and later `Mix/`, `Effects/`, `Modulation/`) with **one subfolder per oscillator type** underneath. **Done at cleanup time on purpose, while only one section existed** — the move was a rename plus an include-path fix rather than a refactor, so the mixer and effects sections are born into the right shape instead of being migrated into it later. Purely organizational: no runtime behavior changed, and the formal C++ `Section` interface is deliberately still absent (it gets extracted from two real examples when section #2 exists, not designed against this one). See [`docs/conventions.md`](docs/conventions.md) → "Section folders".

**`TuningComponent` deliberately did *not* move with it.** It is used only by [`TuningPanelComponent`](docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md), so section-locality would have justified pulling it in — but the developer's ruling (2026-08-08) was that it is a **reusable widget**, so it stays in `src/Graphics/Units/` beside `PresetBrowserComponent`, with `TuningConfig` in `Graphics/Configs/Units/`. The rejected alternative was `src/Generate/` (treating tuning as per-oscillator-generic infrastructure a future wavetable oscillator would reuse); it lost because `Graphics/` is the reusable-library root and a tuning field is a widget, not generator content.

**The engine passed through four implementations.** In order: `std::sin` per sample → CORDIC (2025-12) → the recurrence relation still in use (2025-12-29) → a late Fourier/IFFT excursion (2026-01) that was abandoned. Full detail, including why each was abandoned, is in [`docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md) and [`docs/human-documentation/src/Core/Util/Cordic.md`](docs/human-documentation/src/Core/Util/Cordic.md).

### The 2026-06-25 extraction — this folder's defining structural event

For most of its life there was **no [`HarmonicEditor`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md) file**. From `58de49f` (2025-11-09) through the old repo's end, the entire harmonic editor lived *inside* `OvertoneComponent`: the slider, label and switch arrays, the viewport, the zoom and slope controls, and the slope conversion functions were all members of that one class.

**What prompted the split was building `TuningComponent`, and the reasoning was about layout, not file size.** The developer realized the positioning system "would be much easier if [`OvertoneComponent`] only had to take care of the positioning & sizing of the **blocks** that make up the oscillator, instead of directly handling the actual sliders & other elements all in one block." That is the block/child contract stated above — and `HarmonicEditor` exists because the extraction is what *made* it a block.

**It happened in the gap period with no commit of its own** — the files are stamped 2026-06-25, one day before this repository's first commit, and arrive already split.

**Three things did not survive the extraction**, and none is explained by any commit:
- **`harmonic_switches`** — a per-harmonic `juce::Button` array, **declared for six months and never once referenced**. They were intended as per-harmonic **mute toggles**, whose one real benefit was muting a harmonic *without losing its volume setting*. **Killed on space cost** — a toggle per harmonic "takes away too much space for the benefits it adds" — with the original plan (sharing the label's space) judged to have strange interaction patterns anyway. If the functionality is ever wanted it returns as a **right-click menu action**, not an always-on control.
- **The `SliderAttachment` arrays** — see [`docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md).
- **Two `LookAndFeel` members**, deleted at `a0bcf0e` when sliders became self-painting.

**And two things survived that shouldn't have:** `OvertoneComponent` carried an `APVTS::Listener` inheritance that nothing registered, and a public `registry` member — both leftovers of the same split. **Both were cleaned up on 2026-08-08**: the listener base and its empty `parameterChanged` are gone, and `registry` is private (a getter, not a public field, if access is ever needed again). See [`docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md`](docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md).

**A layout arc followed, and it ended in a reversal.** `OvertoneComponent::resized()` originally used percentage fraction math; `a2df52c` made it the **first production consumer of `layoutRow()`**. A five-commit correctness arc on [`TuningPanelComponent`](docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md) then ended with the per-component local scaling system being **removed entirely** in favour of a single editor-wide step — see that file and `docs/human-documentation/src/Core/Managers/GlobalScaleManager.md`.

**The pitch-modulation era (2026-07-13 → 07-16) is the best-documented stretch here** — four commits and five `lessons.md` entries covering an unbounded-voice-growth fix, parameter-pointer caching, and five correctness bugs found by manual testing. All of it is in [`docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md).

## Open questions / friction with Plugin-vision

- **Where the carried-over parameters live is unsettled.** §5 says the **lane** owns the components that persist across a type switch (tuning, output, future scale slot). The developer instead leans toward the **generator** owning them, with per-parameter carry-over rules defined for a swap — motivated by making it easy to **move an oscillator from one lane to another**, a capability §5 does not currently describe. He explicitly flagged his own uncertainty: "IDK if this is a correct separation of responsibilities… once the demo is done & V1 is being planned, we will make a better judgement here." → **A current lean with a named decision point, not a decision.**
- **The voice model is thinner than §7 requires** — no envelope, no release, velocity ignored. Deferred by method, not overlooked; a **global five-stage AHDSR** is scheduled next. See [`docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md).
- **Voice handling may leave this folder entirely** — the developer's forward note is that voicing "might… need to be part of the core files, as a separated system, rather than having each oscillator doing voice handling itself." See [`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md).
- **All three harmonic arrays now exist, and the third one has no writer.** The 2025 design specified `Volume`, `Phase` and **`Frequency`**, plus data-level effects manipulating them. This entry said the model was two-thirds built until 2026-08-27, when the ratio array became domain state alongside the other two — noticed stale on 2026-08-28 while the waveform display was being built against those arrays. What has *not* changed is that nothing can write a non-integer ratio: the **demo's remapper effect** is still what will produce them, and it is also what will force the waveform display to face a limitation it currently gets away with. See [`docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md) and [`docs/human-documentation/src/Generate/Overtone/WaveformReconstruction.md`](docs/human-documentation/src/Generate/Overtone/WaveformReconstruction.md).
- **Chapter 5.1 will rename this folder** to `src/Generate/Overtone/`. That has not happened, so these docs describe the current tree.

## Reference

- [`docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md`](docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md) — the generator's top-level panel; positions the row of blocks.
- [`docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md) — the DSP: voice pool, tuning, and the recurrence-relation oscillator bank.
- [`docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md`](docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md) — headerless wrapper giving the tuning component a fixed, opaque row slot.
- [`docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md) — the 512-harmonic volume/phase editor, with zoom and slope.
- [`docs/human-documentation/src/Generate/Overtone/WaveformReconstruction.md`](docs/human-documentation/src/Generate/Overtone/WaveformReconstruction.md) — the headless array-to-cycle function behind the waveform display; one inverse FFT, no graphics.
- [`docs/human-documentation/src/Generate/Overtone/OvertoneConfig.md`](docs/human-documentation/src/Generate/Overtone/OvertoneConfig.md) — the row-split ratio and the panel child key.
- [`docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditorConfig.md`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditorConfig.md) — the bank's zoom, slope and snap data.
- [`docs/human-documentation/src/Graphics/Units/OutputSectionComponent.md`](docs/human-documentation/src/Graphics/Units/OutputSectionComponent.md) — the per-oscillator output module: level knob, readout, mute and invert. **No longer one of this module's files** — it moved to `Graphics/Units/` on 2026-09-03, since it is shared by every oscillator type; listed here because the generator row still builds one.
- [`docs/human-documentation/src/Graphics/Configs/Units/OutputSectionConfig.md`](docs/human-documentation/src/Graphics/Configs/Units/OutputSectionConfig.md) — its child keys and four authored row heights. Moved with it, to `Graphics/Configs/Units/`.
- [`docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md) — the waveform display block: a framed panel hosting one view at a time, plus the options menu.
- [`docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayConfig.md`](docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayConfig.md) — its panel and view child keys, and the options button's size.
- [`docs/human-documentation/src/Generate/Overtone/Units/Views/_module.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/_module.md) — the interchangeable pictures that block can show, and the host/view rule behind them.
- [`docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformViewComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformViewComponent.md) — the abstract base a view derives; deliberately declares no tick.
- [`docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.md) — one cycle reconstructed from the harmonic arrays; the folder's only read-only component.
- [`docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewConfig.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewConfig.md) — that view's trace colour and thickness, and nothing else.

## Source files

**Related — source for files this doc refers to:**
- [`src/Generate/Overtone/Units/HarmonicEditor.h`](src/Generate/Overtone/Units/HarmonicEditor.h)
- [`src/Generate/Overtone/Units/HarmonicEditor.cpp`](src/Generate/Overtone/Units/HarmonicEditor.cpp)
- [`src/Generate/Overtone/OvertoneComponent.h`](src/Generate/Overtone/OvertoneComponent.h)
- [`src/Generate/Overtone/OvertoneComponent.cpp`](src/Generate/Overtone/OvertoneComponent.cpp)
- [`src/Generate/Overtone/OvertoneEngine.h`](src/Generate/Overtone/OvertoneEngine.h)
- [`src/Generate/Overtone/OvertoneEngine.cpp`](src/Generate/Overtone/OvertoneEngine.cpp)
- [`src/Core/Parameters/ParameterRegistry.h`](src/Core/Parameters/ParameterRegistry.h)
- [`src/Core/Parameters/ParameterRegistry.cpp`](src/Core/Parameters/ParameterRegistry.cpp)
- [`src/Graphics/Units/PresetBrowserComponent.h`](src/Graphics/Units/PresetBrowserComponent.h)
- [`src/Graphics/Units/PresetBrowserComponent.cpp`](src/Graphics/Units/PresetBrowserComponent.cpp)
- [`src/Graphics/Units/TuningComponent.h`](src/Graphics/Units/TuningComponent.h)
- [`src/Graphics/Units/TuningComponent.cpp`](src/Graphics/Units/TuningComponent.cpp)
- [`src/Generate/Overtone/TuningPanelComponent.h`](src/Generate/Overtone/TuningPanelComponent.h)
- [`src/Generate/Overtone/TuningPanelComponent.cpp`](src/Generate/Overtone/TuningPanelComponent.cpp)
- [`src/Graphics/Units/OutputSectionComponent.h`](src/Graphics/Units/OutputSectionComponent.h)
- [`src/Graphics/Units/OutputSectionComponent.cpp`](src/Graphics/Units/OutputSectionComponent.cpp)
- [`src/Generate/Overtone/Units/WaveformDisplayComponent.h`](src/Generate/Overtone/Units/WaveformDisplayComponent.h)
- [`src/Generate/Overtone/Units/WaveformDisplayComponent.cpp`](src/Generate/Overtone/Units/WaveformDisplayComponent.cpp)
- [`src/Generate/Overtone/Units/Views/WaveformViewComponent.h`](src/Generate/Overtone/Units/Views/WaveformViewComponent.h)
- [`src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.h`](src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.h)
- [`src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.cpp`](src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.cpp)
- [`src/Generate/Overtone/WaveformReconstruction.h`](src/Generate/Overtone/WaveformReconstruction.h)
- [`src/Generate/Overtone/WaveformReconstruction.cpp`](src/Generate/Overtone/WaveformReconstruction.cpp)

- 2026-11-09: the developer removed the editor-wide downscale because shrunk controls were too small to use and the ladder cost more than a smaller window is worth, so 1300×720 is now the default and minimum size; rejected: keeping the 0.5–1.0 ladder.
