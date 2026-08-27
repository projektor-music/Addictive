# OvertoneComponent

## Related docs
- Module doc: [`docs/human-documentation/src/Generate/Overtone/_module.md`](docs/human-documentation/src/Generate/Overtone/_module.md) — the block/child layout contract this class is the container half of.
- Base class: [`docs/human-documentation/src/Graphics/Components/General/PanelComponent.md`](docs/human-documentation/src/Graphics/Components/General/PanelComponent.md); the row mechanism it calls: [`docs/human-documentation/src/Graphics/Components/BaseComponent.md`](docs/human-documentation/src/Graphics/Components/BaseComponent.md).
- Its children: [`docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md`](docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md), [`docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md).
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §4.1 "OSC Tab", §3 "Signal Chain" — the lane model this class currently stands in for.

## Role
The additive generator's top-level panel: it owns the generator's four blocks and positions them as one row, and does nothing else.

## Design reasoning

**It positions blocks; it does not lay out controls.** `resized()` reserves the header strip, takes the top three-fifths (now `config.getTopRowNumerator()`/`getTopRowDenominator()`), and hands four children to `layoutRow()`. Every child then lays out its own interior. This is the folder's organizing principle and the reason this class is short — see [`docs/human-documentation/src/Generate/Overtone/_module.md`](docs/human-documentation/src/Generate/Overtone/_module.md). Before the 2026-06-25 extraction this same class held 512 sliders directly.

**Row composition is expressed entirely through per-axis fixed sizes, not through arithmetic here.** [`TuningPanelComponent`](docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md) declares a fixed width (200) and a flexible height, so it stretches to fill the row's cross axis while keeping its width; [`OutputSectionComponent`](docs/human-documentation/src/Generate/Overtone/Units/OutputSectionComponent.md) is likewise fixed-width (150), and inherits that declaration from its own `PanelConfig` rather than overriding the getters; [`HarmonicEditor`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md) and `waveformDisplayPanel` declare no fixed axis at all and split whatever remains **evenly** — `layoutRow()`'s default, since no per-child weighting mechanism exists yet. The consequence worth knowing: changing the row's proportions is a config edit, not a code edit.

**`PanelComponent::resized()` is called *last*, deliberately.** The base class's layout pass includes a child-visibility check that hides children still sitting at y=0, so running it before positioning would hide everything. The same inversion appears in [`TuningPanelComponent`](docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md), and both files carry the comment explaining it.

**`paint()` exists only to delegate.** It calls `PanelComponent::paint(g)` so the base can draw its outline — an explicit override rather than an omission, because omitting it would be indistinguishable from forgetting.

**One of the four children is deliberate throwaway scaffolding, and until 2026-08-27 it was two.** `waveformDisplayPanel` is an outline-only placeholder with no content, added specifically to exercise `layoutRow()` with more than two members; its fixed-width counterpart became the real [`OutputSectionComponent`](docs/human-documentation/src/Generate/Overtone/Units/OutputSectionComponent.md) on 2026-08-27, which kept the placeholder's fixed-width/flexing-height declaration exactly so that coverage survived the swap. The header documents it as disposable and says why to keep it anyway — a four-member row with mixed fixed and flexible children is what exercises `layoutRow()`'s hard cases, and it has already caught two layout bugs a two-member row could not have surfaced. What they *stand in for* was specified in 2025, not invented for the test (see History). *(Until 2026-07-26 the `.cpp` carried a second copy of this note; it was removed as a duplicate, leaving the header as the single statement.)*

## History & evolution

**Created 2025-11-01, first committed at `0b13e01`** (2025-11-02) in the old repository — the same commit that added the tab system. It has been a [`PanelComponent`](docs/human-documentation/src/Graphics/Components/General/PanelComponent.md) subclass since that moment, which is the origin of the inheritance-vs-composition split later noticed across the codebase (Units use composition; this uses inheritance, and no decision was ever made between them).

**Its constructor collapsed in three steps**, tracking the Graphics config work rather than anything generator-specific: **16 positional arguments** in the old repo (header text, five booleans, text metrics, six `ColourManager::Type` values, the APVTS) → a single `const PanelConfig&` at `c4901a0` → a single `ConfigKeys::PanelType` key at `a7d2200` → `(key, registry)`. **On 2026-07-26 that key changed type** from `PanelType` to `OvertoneType`: it now resolves this component's own config, which holds the panel key as a child key. The argument *count* is unchanged — the point of the child key was to keep it that way.

**It used to be the harmonic editor.** From `58de49f` (2025-11-09) until the 2026-06-25 extraction, the slider/label/switch arrays, the viewport, the zoom and slope controls and the slope conversion functions were all members of *this* class. The extraction — prompted by building [`TuningComponent`](docs/human-documentation/src/Graphics/Units/TuningComponent.md) and reasoned about as a layout problem — is covered in [`docs/human-documentation/src/Generate/Overtone/_module.md`](docs/human-documentation/src/Generate/Overtone/_module.md). Its most important consequence for this file is that the slope conversion left: **this file was "too macro… to handle details like conversions of individual parameters,"** and that reasoning is now a general principle in the project.

**The layout arc.** `resized()` originally used an `OvertoneLayout` fraction struct — percentage math, including a `waveformWidthFraction` field reserving space for a waveform viewer that **did not exist**. `a2df52c` (2026-07-09) deleted that struct and made this class the **first production consumer of `layoutRow()`**; the commit's stated purpose was that "TuningComponent no longer scales with the window." `3bd0dec` then moved the row onto per-axis fixed sizes.

**The dummy panels arrived at `0d65ca2`** (2026-07-12) to stress `layoutRow()` with four members instead of two — and immediately earned their place by surfacing two real bugs: the **multi-fixed-sibling** bug (each fixed child measured its fit against the whole row, ignoring other fixed siblings' claims, which went unnoticed while every row had only one) and the **compounding-transform** bug that ended in the local scaling system being removed entirely (see [`docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md`](docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md)).

**What they stand in for was written down in 2025.** The old repository's vault (`Docs/Architecture/Architecture.md` §1, "Generators Panel") already specified "a harmonic editor **and a wavecycle display** similar to a wavetable display but without the ability to show changes over time due to non harmonic frequency values," plus per-generator volume, panning, unison with detune and width, tuning, and a key-tracking graph. So both were placeholders for a specified design, not invented geometry -- and the output section is now the first of the two to be built to it.

**Two pieces of the extraction's scaffolding outlived it and were removed on 2026-08-08.** When the 512 sliders lived here, this class was genuinely parameter-reactive: it derived `juce::AudioProcessorValueTreeState::Listener` and held `registry` where its slider code could reach it. The 2026-06-25 `HarmonicEditor` extraction moved the sliders — and the listener registration with them — but left both behind. What remained was an **empty interface implementation that falsely advertised the component as parameter-reactive** (`addParameterListener` appears only in [`HarmonicEditor`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md)) plus a public data member nothing outside the class read. The developer's rulings: the listener is "clearly remove, leftover code from old implementation"; the field is an oversight, and **"if future access is needed that should be provided through a get method, not by having the field public"** — so a later consumer (a lane system, preset or randomization enumeration) adds `getRegistry()` rather than reverting the field. `registry` is kept rather than deleted outright because the reference must outlive the children it was handed to, even though nothing reads it after construction.

## Open questions / friction with Plugin-vision

- **This class fuses the lane and the generator.** It owns [`HarmonicEditor`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md) (type-specific) alongside [`TuningPanelComponent`](docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md) and the output module — both of which §5 calls **shared lane components** that persist across a type switch. The developer's evaluation: `OvertoneComponent` **is the swappable content**, with lanes deferred to V1 and a dedicated lanes area expected in the future `Generate/` folder. So the lane-level responsibilities here are **transitional**. Whether the carried-over *parameters* end up owned by the lane (as §5 currently says) or by the generator (his lean, motivated by moving oscillators between lanes) is explicitly undecided until V1 planning.
- **[`PluginEditor`](docs/human-documentation/src/PluginEditor.md) owns exactly one, named `testGenerator`.** The eight-lane model has no representation yet.
- **No per-child weighting in `layoutRow()`.** The two flexible children split the remainder evenly because that is the only option; a real waveform display and harmonic editor may not want a 50/50 split.

## Reference

- `OvertoneComponent(ConfigKeys::OvertoneType key, ParameterRegistry& registry, DomainStateRegistry& domainState)` — resolves its own [`OvertoneConfig`](docs/human-documentation/src/Generate/Overtone/OvertoneConfig.md), passes that config's `getPanelKey()` up to the base class, and constructs all four children. **One key, not two** (see below).
- `void paint(juce::Graphics&) override` — delegates to `PanelComponent::paint()` so the base draws its outline.
- `void resized() override` — reserves `getContentTop()`, takes the top `(height / denominator) * numerator` — `⅗` as authored, divide-then-multiply so the integer truncation matches what the layout was eyeballed against — calls `layoutRow({ tuningPanel, harmonicEditor, waveformDisplayPanel, outputSection }, top)`, then calls `PanelComponent::resized()` **last**.
- `ParameterRegistry& registry` / `DomainStateRegistry& domainState` *(private)* — passed to the children that need them at construction; **nothing reads them afterwards**, including this class. Add a getter rather than making one public again. `domainState` arrived 2026-08-27 with the output module, which is its only consumer.
- `std::unique_ptr<HarmonicEditor> harmonicEditor` *(private)* — flexible on both axes.
- `std::unique_ptr<TuningPanelComponent> tuningPanel` *(private)* — fixed width, flexible height.
- `std::unique_ptr<PanelComponent> waveformDisplayPanel` *(private)* — throwaway placeholder, flexible; stands in for the wavecycle display.
- `std::unique_ptr<OutputSectionComponent> outputSection` *(private)* — the real output module since 2026-08-27, fixed width. See [its own doc](docs/human-documentation/src/Generate/Overtone/Units/OutputSectionComponent.md).
- `JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR`.

## Source files

**Documents this file:**
- [`src/Generate/Overtone/OvertoneComponent.h`](src/Generate/Overtone/OvertoneComponent.h)
- [`src/Generate/Overtone/OvertoneComponent.cpp`](src/Generate/Overtone/OvertoneComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Generate/Overtone/Units/HarmonicEditor.h`](src/Generate/Overtone/Units/HarmonicEditor.h)
- [`src/Generate/Overtone/Units/HarmonicEditor.cpp`](src/Generate/Overtone/Units/HarmonicEditor.cpp)
- [`src/Graphics/Components/General/PanelComponent.h`](src/Graphics/Components/General/PanelComponent.h)
- [`src/Graphics/Components/General/PanelComponent.cpp`](src/Graphics/Components/General/PanelComponent.cpp)
- [`src/PluginEditor.h`](src/PluginEditor.h)
- [`src/PluginEditor.cpp`](src/PluginEditor.cpp)
- [`src/Graphics/Units/TuningComponent.h`](src/Graphics/Units/TuningComponent.h)
- [`src/Graphics/Units/TuningComponent.cpp`](src/Graphics/Units/TuningComponent.cpp)
- [`src/Generate/Overtone/TuningPanelComponent.h`](src/Generate/Overtone/TuningPanelComponent.h)
- [`src/Generate/Overtone/TuningPanelComponent.cpp`](src/Generate/Overtone/TuningPanelComponent.cpp)
